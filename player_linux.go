//go:build linux

package main

/*
#include "platform.h"
#include <dlfcn.h>
#include <stdint.h>

typedef struct snd_pcm snd_pcm_t;
static void *gomusicAlsaLib;
static snd_pcm_t *gomusicPcm;
static int (*gomusicOpen)(snd_pcm_t **, const char *, int, int);
static int (*gomusicSetParams)(snd_pcm_t *, int, int, unsigned, unsigned, int, unsigned);
static long (*gomusicWritei)(snd_pcm_t *, const void *, unsigned long);
static int (*gomusicRecover)(snd_pcm_t *, int, int);
static int (*gomusicDrop)(snd_pcm_t *);
static int (*gomusicClose)(snd_pcm_t *);

static int gomusicAlsaInit(void) {
    if (gomusicPcm) return 0;
    if (!gomusicAlsaLib) {
        gomusicAlsaLib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!gomusicAlsaLib) return -1;
        gomusicOpen = dlsym(gomusicAlsaLib, "snd_pcm_open");
        gomusicSetParams = dlsym(gomusicAlsaLib, "snd_pcm_set_params");
        gomusicWritei = dlsym(gomusicAlsaLib, "snd_pcm_writei");
        gomusicRecover = dlsym(gomusicAlsaLib, "snd_pcm_recover");
        gomusicDrop = dlsym(gomusicAlsaLib, "snd_pcm_drop");
        gomusicClose = dlsym(gomusicAlsaLib, "snd_pcm_close");
        if (!gomusicOpen || !gomusicSetParams || !gomusicWritei || !gomusicRecover || !gomusicDrop || !gomusicClose) return -2;
    }
    if (gomusicOpen(&gomusicPcm, "default", 0, 0) < 0) return -3;
    if (gomusicSetParams(gomusicPcm, 2, 3, 2, 44100, 1, 500000) < 0) {
        gomusicClose(gomusicPcm);
        gomusicPcm = NULL;
        return -4;
    }
    return 0;
}
static int gomusicAlsaReady(void) { return gomusicPcm != NULL; }
static int gomusicAlsaWrite(const void *buf, int frames) {
    if (!gomusicPcm) return -1;
    long n = gomusicWritei(gomusicPcm, buf, (unsigned long)frames);
    if (n < 0) {
        if (gomusicRecover(gomusicPcm, (int)n, 0) < 0) return -2;
        n = gomusicWritei(gomusicPcm, buf, (unsigned long)frames);
    }
    return (int)n;
}
static void gomusicAlsaClose(void) {
    if (gomusicPcm) {
        gomusicDrop(gomusicPcm);
        gomusicClose(gomusicPcm);
        gomusicPcm = NULL;
    }
}
*/
import "C"
import (
	"math"
	"os"
	"sync"
	"sync/atomic"
	"time"
	"unsafe"

	"github.com/gopxl/beep/v2"
	"github.com/gopxl/beep/v2/flac"
	"github.com/gopxl/beep/v2/mp3"
	"github.com/gopxl/beep/v2/vorbis"
)

const outputSampleRate = beep.SampleRate(44100)

var (
	playerMu      sync.Mutex
	pcmMu         sync.Mutex
	playerReady   bool
	playerFile    *os.File
	playerStream  beep.StreamSeekCloser
	playerOut     beep.Streamer
	playerFormat  beep.Format
	playerPlaying bool
	playerPaused  bool
	playerVolume  = 80
	playerLastErr string
	playerGen     atomic.Uint64
	playerEnded   atomic.Bool
)

func wrapStreamer(s beep.StreamSeekCloser, rate beep.SampleRate) beep.Streamer {
	if rate == outputSampleRate {
		return s
	}
	return beep.Resample(2, rate, outputSampleRate, s)
}

func stopLocked() {
	playerGen.Add(1)
	playerEnded.Store(false)
	if playerStream != nil {
		_ = playerStream.Close()
	}
	if playerFile != nil {
		_ = playerFile.Close()
	}
	playerStream = nil
	playerOut = nil
	playerFile = nil
	playerPlaying = false
	playerPaused = false
	playerFormat = beep.Format{}
	pcmMu.Lock()
	C.gomusicAlsaClose()
	pcmMu.Unlock()
	playerReady = false
}

func feedLoop(gen uint64) {
	samples := make([][2]float64, 2048)
	pcm := make([]int16, 2048*2)
	for {
		playerMu.Lock()
		if playerGen.Load() != gen || playerStream == nil || playerOut == nil {
			playerMu.Unlock()
			return
		}
		if playerPaused {
			playerMu.Unlock()
			time.Sleep(10 * time.Millisecond)
			continue
		}
		n, ok := playerOut.Stream(samples)
		gain := float64(playerVolume) / 100.0
		if gain < 0 {
			gain = 0
		}
		playerMu.Unlock()
		if n == 0 && !ok {
			if playerGen.Load() == gen {
				playerEnded.Store(true)
			}
			return
		}
		for i := 0; i < n; i++ {
			l := samples[i][0] * gain
			r := samples[i][1] * gain
			if l > 1 {
				l = 1
			} else if l < -1 {
				l = -1
			}
			if r > 1 {
				r = 1
			} else if r < -1 {
				r = -1
			}
			pcm[i*2] = int16(math.Round(l * 32767))
			pcm[i*2+1] = int16(math.Round(r * 32767))
		}
		pcmMu.Lock()
		for off := 0; off < n; {
			if playerGen.Load() != gen || C.gomusicAlsaReady() == 0 {
				pcmMu.Unlock()
				return
			}
			w := int(C.gomusicAlsaWrite(unsafe.Pointer(&pcm[off*2]), C.int(n-off)))
			if w <= 0 {
				pcmMu.Unlock()
				if playerGen.Load() == gen {
					playerMu.Lock()
					playerLastErr = "音频输出失败"
					playerEnded.Store(true)
					playerMu.Unlock()
				}
				return
			}
			off += w
		}
		pcmMu.Unlock()
		if !ok {
			if playerGen.Load() == gen {
				playerEnded.Store(true)
			}
			return
		}
	}
}

func playFile(p string, volumePercent int) bool {
	playerMu.Lock()
	defer playerMu.Unlock()
	playerLastErr = ""
	stopLocked()
	f, err := os.Open(p)
	if err != nil {
		playerLastErr = "打开音频失败: " + err.Error()
		return false
	}
	var head [4]byte
	n, _ := f.Read(head[:])
	_, _ = f.Seek(0, 0)
	if n < 4 {
		f.Close()
		playerLastErr = "音频文件不完整"
		return false
	}
	var stream beep.StreamSeekCloser
	var format beep.Format
	switch string(head[:4]) {
	case "fLaC":
		stream, format, err = flac.Decode(f)
	case "OggS":
		stream, format, err = vorbis.Decode(f)
	default:
		stream, format, err = mp3.Decode(f)
	}
	if err != nil {
		f.Close()
		playerLastErr = "音频解码失败: " + err.Error()
		return false
	}
	pcmMu.Lock()
	rc := int(C.gomusicAlsaInit())
	pcmMu.Unlock()
	if rc != 0 {
		stream.Close()
		f.Close()
		playerLastErr = "音频设备初始化失败（需要 libasound.so.2）"
		return false
	}
	playerReady = true
	playerFile = f
	playerStream = stream
	playerFormat = format
	playerOut = wrapStreamer(stream, format.SampleRate)
	playerPlaying = true
	playerPaused = false
	playerEnded.Store(false)
	if volumePercent < 0 {
		volumePercent = 0
	}
	if volumePercent > 100 {
		volumePercent = 100
	}
	playerVolume = volumePercent
	gen := playerGen.Add(1)
	go feedLoop(gen)
	return true
}

//export audioPlay
func audioPlay(path *C.WCHAR, volumePercent C.int) C.int {
	if playFile(readWide(path), int(volumePercent)) {
		return 1
	}
	return 0
}

//export audioToggle
func audioToggle() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil {
		return 0
	}
	playerPaused = !playerPaused
	playerPlaying = !playerPaused
	if playerPaused {
		return 0
	}
	return 1
}

//export audioSeek
func audioSeek(seconds C.int) C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil {
		return 0
	}
	target := int(float64(seconds) * float64(playerFormat.SampleRate))
	if target < 0 {
		target = 0
	}
	if target > playerStream.Len() {
		target = playerStream.Len()
	}
	if err := playerStream.Seek(target); err != nil {
		return 0
	}
	playerOut = wrapStreamer(playerStream, playerFormat.SampleRate)
	playerEnded.Store(false)
	gen := playerGen.Add(1)
	go feedLoop(gen)
	return 1
}

//export audioRestart
func audioRestart() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil {
		return 0
	}
	if err := playerStream.Seek(0); err != nil {
		return 0
	}
	playerOut = wrapStreamer(playerStream, playerFormat.SampleRate)
	playerPaused = false
	playerPlaying = true
	playerEnded.Store(false)
	gen := playerGen.Add(1)
	go feedLoop(gen)
	return 1
}

//export audioSetVolume
func audioSetVolume(percent C.int) {
	playerMu.Lock()
	v := int(percent)
	if v < 0 {
		v = 0
	}
	if v > 100 {
		v = 100
	}
	playerVolume = v
	playerMu.Unlock()
}

//export audioPositionMs
func audioPositionMs() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil || playerFormat.SampleRate == 0 {
		return 0
	}
	p := playerStream.Position()
	if p < 0 {
		p = 0
	}
	return C.int(float64(p) * 1000 / float64(playerFormat.SampleRate))
}

//export audioLengthMs
func audioLengthMs() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil || playerFormat.SampleRate == 0 {
		return 0
	}
	return C.int(float64(playerStream.Len()) * 1000 / float64(playerFormat.SampleRate))
}

//export audioEnded
func audioEnded() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil {
		return 0
	}
	if playerEnded.Load() {
		return 1
	}
	return 0
}

//export audioStop
func audioStop() {
	playerMu.Lock()
	defer playerMu.Unlock()
	stopLocked()
}

//export audioLastError
func audioLastError(buf *C.WCHAR, cap C.int) {
	playerMu.Lock()
	msg := playerLastErr
	playerMu.Unlock()
	copyWide(buf, cap, msg)
}
