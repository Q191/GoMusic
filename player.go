//go:build windows

package main

/*
#include "platform.h"
*/
import "C"
import (
	"math"
	"os"
	"sync"
	"sync/atomic"

	"github.com/gopxl/beep/v2"
	"github.com/gopxl/beep/v2/effects"
	"github.com/gopxl/beep/v2/flac"
	"github.com/gopxl/beep/v2/mp3"
	"github.com/gopxl/beep/v2/speaker"
	"github.com/gopxl/beep/v2/vorbis"
)

const outputSampleRate = beep.SampleRate(44100)

var (
	playerMu      sync.Mutex
	playerReady   bool
	playerFile    *os.File
	playerStream  beep.StreamSeekCloser
	playerCtrl    *beep.Ctrl
	playerVolume  *effects.Volume
	playerFormat  beep.Format
	playerPlaying bool
	playerLastErr string
	playerGen     atomic.Uint64
	playerEnded   atomic.Bool
)

func volumeValue(percent int) (float64, bool) {
	if percent <= 0 {
		return 0, true
	}
	if percent > 100 {
		percent = 100
	}
	if percent >= 100 {
		return 0, false
	}
	return math.Log2(float64(percent) / 100.0), false
}

func wrapStreamer(s beep.StreamSeekCloser, rate beep.SampleRate) beep.Streamer {
	if rate == outputSampleRate {
		return s
	}
	return beep.Resample(2, rate, outputSampleRate, s)
}

func stopLocked() {
	playerGen.Add(1)
	playerEnded.Store(false)
	speaker.Clear()
	if playerCtrl != nil {
		speaker.Lock()
		playerCtrl.Streamer = nil
		speaker.Unlock()
	}
	if playerStream != nil {
		_ = playerStream.Close()
	}
	if playerFile != nil {
		_ = playerFile.Close()
	}
	playerStream = nil
	playerCtrl = nil
	playerVolume = nil
	playerFile = nil
	playerPlaying = false
	playerFormat = beep.Format{}
}

func startSeqLocked(rate beep.SampleRate) {
	playerCtrl = &beep.Ctrl{Streamer: wrapStreamer(playerStream, rate)}
	vol, silent := volumeValue(100)
	playerVolume = &effects.Volume{Streamer: playerCtrl, Base: 2, Volume: vol, Silent: silent}
	gen := playerGen.Add(1)
	speaker.Play(beep.Seq(playerVolume, beep.Callback(func() {
		if playerGen.Load() == gen {
			playerEnded.Store(true)
		}
	})))
}

func playFile(p string, volumePercent int) bool {
	playerMu.Lock()
	defer playerMu.Unlock()
	playerLastErr = ""
	if playerReady {
		stopLocked()
	}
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
	if !playerReady {
		if err := speaker.Init(outputSampleRate, outputSampleRate.N(500*1e6)); err != nil {
			stream.Close()
			f.Close()
			playerLastErr = "音频设备初始化失败: " + err.Error()
			return false
		}
		playerReady = true
	}
	playerFile = f
	playerStream = stream
	playerFormat = format
	playerPlaying = true
	playerEnded.Store(false)
	startSeqLocked(format.SampleRate)
	audioSetVolumeLocked(volumePercent)
	return true
}

//export audioPlay
func audioPlay(path *C.WCHAR, volumePercent C.int) C.int {
	if playFile(readWide(path), int(volumePercent)) {
		return 1
	}
	return 0
}

func audioSetVolumeLocked(percent int) {
	if playerVolume == nil {
		return
	}
	v, silent := volumeValue(percent)
	playerVolume.Volume = v
	playerVolume.Silent = silent
}

//export audioToggle
func audioToggle() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerCtrl == nil {
		return 0
	}
	speaker.Lock()
	playerCtrl.Paused = !playerCtrl.Paused
	playerPlaying = !playerCtrl.Paused
	state := playerCtrl.Paused
	speaker.Unlock()
	if state {
		return 0
	}
	return 1
}

//export audioSeek
func audioSeek(seconds C.int) C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil || playerCtrl == nil {
		return 0
	}
	target := int(float64(seconds) * float64(playerFormat.SampleRate))
	if target < 0 {
		target = 0
	}
	if target > playerStream.Len() {
		target = playerStream.Len()
	}
	paused := playerCtrl.Paused
	speaker.Clear()
	speaker.Lock()
	err := playerStream.Seek(target)
	if err == nil {
		playerCtrl.Streamer = wrapStreamer(playerStream, playerFormat.SampleRate)
		playerCtrl.Paused = paused
	}
	speaker.Unlock()
	if err != nil {
		return 0
	}
	playerEnded.Store(false)
	gen := playerGen.Add(1)
	speaker.Play(beep.Seq(playerVolume, beep.Callback(func() {
		if playerGen.Load() == gen {
			playerEnded.Store(true)
		}
	})))
	return 1
}

//export audioRestart
func audioRestart() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil || playerCtrl == nil {
		return 0
	}
	// audioSeek already reset the streamer; reuse its logic by seeking to zero.
	speaker.Clear()
	speaker.Lock()
	err := playerStream.Seek(0)
	if err == nil {
		playerCtrl.Streamer = wrapStreamer(playerStream, playerFormat.SampleRate)
		playerCtrl.Paused = false
	}
	speaker.Unlock()
	if err != nil {
		return 0
	}
	playerEnded.Store(false)
	playerPlaying = true
	gen := playerGen.Add(1)
	speaker.Play(beep.Seq(playerVolume, beep.Callback(func() {
		if playerGen.Load() == gen {
			playerEnded.Store(true)
		}
	})))
	return 1
}

//export audioSetVolume
func audioSetVolume(percent C.int) {
	playerMu.Lock()
	defer playerMu.Unlock()
	audioSetVolumeLocked(int(percent))
}

//export audioPositionMs
func audioPositionMs() C.int {
	playerMu.Lock()
	defer playerMu.Unlock()
	if playerStream == nil || playerFormat.SampleRate == 0 {
		return 0
	}
	speaker.Lock()
	p := playerStream.Position()
	speaker.Unlock()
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
	if playerReady {
		stopLocked()
	}
}

//export audioLastError
func audioLastError(buf *C.WCHAR, cap C.int) {
	playerMu.Lock()
	msg := playerLastErr
	playerMu.Unlock()
	copyWide(buf, cap, msg)
}
