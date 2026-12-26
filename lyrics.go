package main

/*
#include "platform.h"
#include <stdlib.h>
#ifdef _WIN32
static char* gomusic_gb_to_utf8(const char* s,int n){
    int w=MultiByteToWideChar(54936,0,s,n,NULL,0);
    if(w<=0)return NULL;
    WCHAR* tmp=(WCHAR*)malloc((w+1)*sizeof(WCHAR));
    if(!tmp)return NULL;
    MultiByteToWideChar(54936,0,s,n,tmp,w);
    int u=WideCharToMultiByte(CP_UTF8,0,tmp,w,NULL,0,NULL,NULL);
    char* out=(char*)malloc(u+1);
    if(out)WideCharToMultiByte(CP_UTF8,0,tmp,w,out,u,NULL,NULL),out[u]=0;
    free(tmp);
    return out;
}
#else
#include <iconv.h>
static char* gomusic_gb_to_utf8(const char* s,int n){
    iconv_t cd=iconv_open("UTF-8","GB18030");
    if(cd==(iconv_t)-1)return NULL;
    size_t cap=(size_t)(n>0?n:1)*4+16,left=cap-1;
    char* out=(char*)malloc(cap);
    if(!out){iconv_close(cd);return NULL;}
    char* in=(char*)s; size_t inleft=(size_t)(n>0?n:0);
    char* dst=out; size_t r=iconv(cd,&in,&inleft,&dst,&left);
    iconv_close(cd);
    if(r==(size_t)-1){free(out);return NULL;}
    *dst=0;
    return out;
}
#endif
static void gomusic_free(void* p){free(p);}
*/
import "C"
import (
	"bytes"
	"compress/zlib"
	"context"
	"encoding/base64"
	"encoding/json"
	"fmt"
	"html"
	"io"
	"net/http"
	"net/url"
	"os"
	"sort"
	"strconv"
	"strings"
	"sync"
	"time"
	"unicode/utf8"
	"unsafe"
)

type lyricLine struct {
	Time int
	Text string
}

var (
	lyricMu     sync.Mutex
	lyricLines  []lyricLine
	lyricStatus int
	lyricGen    int
)

func lyricRequest(ctx context.Context, method, endpoint string, body io.Reader, headers map[string]string) ([]byte, error) {
	req, err := http.NewRequestWithContext(ctx, method, endpoint, body)
	if err != nil {
		return nil, err
	}
	req.Header.Set("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/134.0.0.0 Safari/537.36")
	for k, v := range headers {
		req.Header.Set(k, v)
	}
	resp, err := httpDo(req, 15*time.Second)
	if err != nil {
		return nil, err
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("HTTP %d", resp.StatusCode)
	}
	return io.ReadAll(io.LimitReader(resp.Body, 3<<20))
}

func parseLRC(raw string) []lyricLine {
	raw = strings.ReplaceAll(raw, "\r\n", "\n")
	raw = strings.ReplaceAll(raw, "\r", "\n")
	lines := strings.Split(raw, "\n")
	offset := 0
	var out []lyricLine
	for _, ln := range lines {
		ln = strings.TrimSpace(ln)
		if ln == "" {
			continue
		}
		if strings.HasPrefix(ln, "[offset:") && strings.HasSuffix(ln, "]") {
			if v, err := strconv.Atoi(strings.TrimSuffix(strings.TrimPrefix(ln, "[offset:"), "]")); err == nil {
				offset = v
			}
			continue
		}
		rest := ln
		var stamps []int
		for strings.HasPrefix(rest, "[") {
			end := strings.Index(rest, "]")
			if end < 0 {
				break
			}
			tag := rest[1:end]
			ms, ok := parseLRCTime(tag)
			if !ok {
				break
			}
			stamps = append(stamps, ms)
			rest = rest[end+1:]
		}
		if len(stamps) == 0 {
			continue
		}
		text := strings.TrimSpace(rest)
		if text == "" {
			continue
		}
		for _, ms := range stamps {
			out = append(out, lyricLine{Time: ms + offset, Text: text})
		}
	}
	sort.SliceStable(out, func(i, j int) bool { return out[i].Time < out[j].Time })
	return out
}

func parseLRCTime(tag string) (int, bool) {
	if strings.Contains(tag, ":") {
		parts := strings.SplitN(tag, ":", 2)
		if len(parts) != 2 {
			return 0, false
		}
		mm, err := strconv.Atoi(strings.TrimSpace(parts[0]))
		if err != nil {
			return 0, false
		}
		sec, err := strconv.ParseFloat(strings.TrimSpace(parts[1]), 64)
		if err != nil {
			return 0, false
		}
		return mm*60000 + int(sec*1000+0.5), true
	}
	return 0, false
}

func decodeGB18030Bytes(b []byte) string {
	if len(b) == 0 {
		return ""
	}
	if utf8.Valid(b) {
		return string(b)
	}
	cs := C.CBytes(b)
	defer C.free(cs)
	p := C.gomusic_gb_to_utf8((*C.char)(cs), C.int(len(b)))
	if p == nil {
		return ""
	}
	defer C.gomusic_free(unsafe.Pointer(p))
	return C.GoString(p)
}

func fetchKuwoNewlyric(ctx context.Context, id string) string {
	plain := "user=12345,web,web,web&requester=localhost&req=1&rid=MUSIC_" + id
	key := []byte("yeelion")
	mixed := make([]byte, len(plain))
	for i := range plain {
		mixed[i] = plain[i] ^ key[i%len(key)]
	}
	enc := strings.ReplaceAll(base64.StdEncoding.EncodeToString(mixed), "+", "%2B")
	endpoint := "http://newlyric.kuwo.cn/newlyric.lrc?" + enc
	b, err := lyricRequest(ctx, "GET", endpoint, nil, map[string]string{
		"Referer":    "http://www.kuwo.cn/",
		"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/148.0.0.0 Safari/537.36",
	})
	if err != nil || !bytes.HasPrefix(b, []byte("tp=content")) {
		return ""
	}
	start := -1
	if i := bytes.Index(b, []byte("\r\n\r\n")); i >= 0 {
		start = i + 4
	} else if i := bytes.Index(b, []byte("\n\n")); i >= 0 {
		start = i + 2
	}
	if start < 0 || start >= len(b) {
		return ""
	}
	zr, err := zlib.NewReader(bytes.NewReader(b[start:]))
	if err != nil {
		return ""
	}
	raw, err := io.ReadAll(io.LimitReader(zr, 2<<20))
	zr.Close()
	if err != nil {
		return ""
	}
	return decodeGB18030Bytes(raw)
}

func lyricCacheLink(item mediaItem) string {
	switch item.source {
	case 0:
		return "http://newlyric.kuwo.cn/newlyric.lrc?rid=MUSIC_" + strings.TrimPrefix(item.ID, "MUSIC_")
	case 1:
		return "https://music.163.com/api/song/lyric?id=" + item.ID
	case 2:
		return "https://krcs.kugou.com/search?hash=" + item.ID
	case 3:
		return "https://c.y.qq.com/lyric/fcgi-bin/fcg_query_lyric_new.fcg?songmid=" + strings.SplitN(item.ID, "#", 2)[0]
	case 5:
		return "http://yinyueku.cn/api.php?types=lyric&id=" + url.QueryEscape(item.ID)
	}
	return ""
}

func cacheLyrics(item mediaItem, raw string) []lyricLine {
	lines := parseLRC(raw)
	if len(lines) == 0 {
		return nil
	}
	dir := appCfg.Cache
	if dir == "" {
		return lines
	}
	if cacheEnsureDir(dir) == nil {
		p := cacheFile(dir, cacheIdentity(item, lyricCacheLink(item)), true)
		tmp := p + fmt.Sprintf(".tmp-%d", os.Getpid())
		if os.WriteFile(tmp, []byte(raw), 0666) == nil {
			if os.Rename(tmp, p) != nil {
				os.Remove(tmp)
			} else {
				touchAccess(p)
				cacheEnforce(dir, currentActiveCache())
			}
		}
	}
	return lines
}

func fetchLyrics(item mediaItem) []lyricLine {
	ctx, cancel := context.WithTimeout(context.Background(), 20*time.Second)
	defer cancel()
	cacheDir := appCfg.Cache
	if cacheDir != "" {
		if p, ok := cacheHit(cacheDir, cacheIdentity(item, lyricCacheLink(item)), true); ok {
			if raw, err := os.ReadFile(p); err == nil {
				if lines := parseLRC(string(raw)); len(lines) > 0 {
					return lines
				}
			}
		}
	}
	switch item.source {
	case 0:
		id := strings.TrimPrefix(item.ID, "MUSIC_")
		if raw := fetchKuwoNewlyric(ctx, id); raw != "" {
			if lines := cacheLyrics(item, raw); len(lines) > 0 {
				return lines
			}
		}
		endpoint := "https://m.kuwo.cn/newh5/singles/songinfoandlrc?musicId=" + url.QueryEscape(id) + "&httpsStatus=1"
		b, err := lyricRequest(ctx, "GET", endpoint, nil, map[string]string{"Referer": "https://www.kuwo.cn/"})
		if err != nil {
			return nil
		}
		var v struct {
			Data struct {
				Lrclist []struct {
					Time string `json:"time"`
					Line string `json:"line"`
				} `json:"lrclist"`
			} `json:"data"`
		}
		if json.Unmarshal(b, &v) != nil {
			return nil
		}
		var raw strings.Builder
		for _, l := range v.Data.Lrclist {
			sec, err := strconv.ParseFloat(l.Time, 64)
			text := strings.TrimSpace(l.Line)
			if err != nil || text == "" {
				continue
			}
			ms := int(sec*1000 + 0.5)
			fmt.Fprintf(&raw, "[%02d:%02d.%02d]%s\n", ms/60000, (ms/1000)%60, (ms%1000)/10, text)
		}
		return cacheLyrics(item, raw.String())
	case 1:
		endpoint := "https://music.163.com/api/song/lyric?id=" + url.QueryEscape(item.ID) + "&lv=1&kv=1&tv=-1"
		b, err := lyricRequest(ctx, "GET", endpoint, nil, map[string]string{"Referer": "https://music.163.com/"})
		if err != nil {
			return nil
		}
		var v struct {
			LRC struct {
				Lyric string `json:"lyric"`
			} `json:"lrc"`
		}
		if json.Unmarshal(b, &v) != nil {
			return nil
		}
		return cacheLyrics(item, v.LRC.Lyric)
	case 2:
		hash := item.ID
		q := url.Values{"ver": {"1"}, "man": {"yes"}, "client": {"mobi"}, "keyword": {item.Title + " - " + item.Artist}, "duration": {strconv.Itoa(item.Seconds)}, "hash": {hash}}
		b, err := lyricRequest(ctx, "GET", "https://krcs.kugou.com/search?"+q.Encode(), nil, map[string]string{"Referer": "https://www.kugou.com/"})
		if err != nil {
			return nil
		}
		var s struct {
			Candidates []struct {
				ID        json.Number `json:"id"`
				Accesskey string      `json:"accesskey"`
			} `json:"candidates"`
		}
		if json.Unmarshal(b, &s) != nil || len(s.Candidates) == 0 {
			return nil
		}
		c := s.Candidates[0]
		q2 := url.Values{"ver": {"1"}, "client": {"pc"}, "id": {c.ID.String()}, "accesskey": {c.Accesskey}, "fmt": {"lrc"}, "charset": {"utf8"}}
		b2, err := lyricRequest(ctx, "GET", "https://lyrics.kugou.com/download?"+q2.Encode(), nil, map[string]string{"Referer": "https://www.kugou.com/"})
		if err != nil {
			return nil
		}
		var d struct {
			Status  int    `json:"status"`
			Content string `json:"content"`
		}
		if json.Unmarshal(b2, &d) != nil || d.Content == "" {
			return nil
		}
		raw, err := base64.StdEncoding.DecodeString(d.Content)
		if err != nil {
			return nil
		}
		return cacheLyrics(item, string(raw))
	case 3:
		mid := strings.SplitN(item.ID, "#", 2)[0]
		endpoint := "https://c.y.qq.com/lyric/fcgi-bin/fcg_query_lyric_new.fcg?songmid=" + url.QueryEscape(mid) + "&format=json&nobase64=1"
		b, err := lyricRequest(ctx, "GET", endpoint, nil, map[string]string{"Referer": "https://y.qq.com/portal/player.html"})
		if err != nil {
			return nil
		}
		var v struct {
			Lyric string `json:"lyric"`
		}
		if json.Unmarshal(b, &v) != nil {
			return nil
		}
		return cacheLyrics(item, html.UnescapeString(v.Lyric))
	case 5:
		parts := strings.Split(item.ID, "#")
		for len(parts) < 5 {
			parts = append(parts, "")
		}
		form := url.Values{"types": {"lyric"}, "id": {parts[3]}, "source": {parts[0]}, "song": {parts[1]}, "sign": {parts[2]}}
		b, err := lyricRequest(ctx, "POST", "http://yinyueku.cn/api.php", strings.NewReader(form.Encode()), map[string]string{"Content-Type": "application/x-www-form-urlencoded", "Referer": "http://yinyueku.cn/"})
		if err != nil {
			return nil
		}
		var v struct {
			Lyric string `json:"lyric"`
		}
		if json.Unmarshal(b, &v) != nil {
			return nil
		}
		return cacheLyrics(item, v.Lyric)
	}
	return nil
}

//export beginLyrics
func beginLyrics(index C.int) {
	i := int(index)
	if i < 0 || i >= len(catalog) {
		lyricMu.Lock()
		lyricGen++
		lyricLines = nil
		lyricStatus = 2
		lyricMu.Unlock()
		return
	}
	item := catalog[i]
	lyricMu.Lock()
	lyricGen++
	gen := lyricGen
	lyricLines = nil
	lyricStatus = 0
	lyricMu.Unlock()
	go func() {
		lines := fetchLyrics(item)
		lyricMu.Lock()
		if gen == lyricGen {
			lyricLines = lines
			if len(lines) == 0 {
				lyricStatus = 2
			} else {
				lyricStatus = 1
			}
		}
		lyricMu.Unlock()
	}()
}

//export lyricsStatus
func lyricsStatus() C.int {
	lyricMu.Lock()
	defer lyricMu.Unlock()
	return C.int(lyricStatus)
}

//export lyricsCount
func lyricsCount() C.int {
	lyricMu.Lock()
	defer lyricMu.Unlock()
	return C.int(len(lyricLines))
}

//export lyricsTime
func lyricsTime(i C.int) C.int {
	lyricMu.Lock()
	defer lyricMu.Unlock()
	n := int(i)
	if n < 0 || n >= len(lyricLines) {
		return 0
	}
	return C.int(lyricLines[n].Time)
}

//export lyricsLine
func lyricsLine(i C.int, buf *C.WCHAR, cap C.int) {
	lyricMu.Lock()
	n := int(i)
	text := ""
	if n >= 0 && n < len(lyricLines) {
		text = lyricLines[n].Text
	}
	lyricMu.Unlock()
	copyWide(buf, cap, text)
}
