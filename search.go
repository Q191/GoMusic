package main

/*
#include "platform.h"
void acceptTrack(int source, WCHAR *name, WCHAR *artist, WCHAR *album, int seconds, int bytes);
*/
import "C"
import (
	"bytes"
	"context"
	"encoding/json"
	"fmt"
	"html"
	"io"
	"net/http"
	"net/url"
	"strconv"
	"strings"
	"sync"
	"sync/atomic"
	"time"
	"unicode/utf16"
	"unsafe"
)

type track struct {
	Title, Artist, Album string
	Seconds, Bytes       int
	ID                   string
}
type singer struct{ Name string }

func names(a []singer) string {
	var out []string
	for _, s := range a {
		out = append(out, s.Name)
	}
	return strings.Join(out, "/")
}

const qqKey = "music.search.SearchCgiService.DoSearchForQQMusicDesktop"
const qqFallbackQ36 = "6c9d3cd110abca9b16311cee10001e717614"

func decodeTracks(src int, b []byte) ([]track, error) {
	var out []track
	switch src {
	case 0:
		var v struct {
			Abslist []struct {
				Name, Songname, Artist, Album string
				Musicrid                      string
				Duration                      json.Number
			}
		}
		if err := json.Unmarshal(b, &v); err != nil {
			return nil, err
		}
		if v.Abslist == nil {
			return nil, fmt.Errorf("缺少 abslist")
		}
		for _, s := range v.Abslist {
			n := s.Name
			if n == "" {
				n = s.Songname
			}
			sec, _ := strconv.Atoi(s.Duration.String())
			out = append(out, track{html.UnescapeString(n), html.UnescapeString(s.Artist), html.UnescapeString(s.Album), sec, 0, strings.TrimPrefix(s.Musicrid, "MUSIC_")})
		}
	case 1:
		var v struct {
			Result struct {
				Songs []struct {
					Name     string
					Artists  []singer
					Album    singer
					Duration int
					ID       json.Number
				}
			}
		}
		if err := json.Unmarshal(b, &v); err != nil {
			return nil, err
		}
		if v.Result.Songs == nil {
			return nil, fmt.Errorf("缺少 songs")
		}
		for _, s := range v.Result.Songs {
			out = append(out, track{s.Name, names(s.Artists), s.Album.Name, s.Duration / 1000, 0, s.ID.String()})
		}
	case 2:
		var v struct {
			Data struct {
				Info []struct {
					Songname, Singername, Filename string
					Album                          string `json:"album_name"`
					Duration, Filesize             int
				}
			}
		}
		if err := json.Unmarshal(b, &v); err != nil {
			return nil, err
		}
		if v.Data.Info == nil {
			var web struct {
				Data struct {
					Lists []struct {
						SongName, SingerName, AlbumName string
						FileHash, ExtName               string
						Duration, FileSize              int
					}
				}
			}
			if err := json.Unmarshal(b, &web); err != nil {
				return nil, err
			}
			if web.Data.Lists == nil {
				return nil, fmt.Errorf("缺少酷狗搜索列表")
			}
			for _, s := range web.Data.Lists {
				if s.FileHash == "" {
					continue
				}
				out = append(out, track{s.SongName, s.SingerName, s.AlbumName, s.Duration, s.FileSize, s.FileHash})
			}
			return out, nil
		}
		for _, s := range v.Data.Info {
			if s.Songname == "" {
				s.Songname = strings.TrimPrefix(s.Filename, s.Singername+" - ")
			}
			out = append(out, track{s.Songname, s.Singername, s.Album, s.Duration, s.Filesize, ""})
		}
	case 3:
		var desktop struct {
			Module struct {
				Data struct {
					Body struct {
						Song struct {
							List []struct {
								Name     string
								Singer   []singer
								Album    singer
								Interval int
								Mid      string
								File     struct {
									Size128Mp3 int `json:"size_128mp3"`
									Size320Mp3 int `json:"size_320mp3"`
									SizeFlac   int `json:"size_flac"`
								}
								Pay struct {
									PayDown int `json:"pay_down"`
								}
							}
						}
					}
				}
			} `json:"music.search.SearchCgiService.DoSearchForQQMusicDesktop"`
		}
		if err := json.Unmarshal(b, &desktop); err != nil {
			return nil, err
		}
		if items := desktop.Module.Data.Body.Song.List; items != nil {
			for _, s := range items {
				prefix, size := "M800", s.File.Size320Mp3
				if s.Pay.PayDown != 0 {
					prefix, size = "", 0
				} else if size == 0 {
					prefix, size = "M500", s.File.Size128Mp3
				}
				out = append(out, track{s.Name, names(s.Singer), s.Album.Name, s.Interval, size, s.Mid + "#" + prefix})
			}
			return out, nil
		}
		var v struct {
			Module struct {
				Data struct {
					Body struct {
						Songs []struct {
							Name, Title string
							Singer      []singer
							Album       singer
							Interval    int
						} `json:"item_song"`
					}
				}
			} `json:"music.search.SearchCgiService.DoSearchForQQMusicMobile"`
		}
		if err := json.Unmarshal(b, &v); err != nil {
			return nil, err
		}
		items := v.Module.Data.Body.Songs
		if items == nil {
			return nil, fmt.Errorf("缺少 item_song")
		}
		for _, s := range items {
			if s.Name == "" {
				s.Name = s.Title
			}
			out = append(out, track{s.Name, names(s.Singer), s.Album.Name, s.Interval, 0, ""})
		}
	case 5:
		var items []struct {
			ID      json.Number `json:"id"`
			Name    string      `json:"name"`
			Album   string      `json:"album"`
			Source  string      `json:"source"`
			Sign    string      `json:"sign"`
			LyricID json.Number `json:"lyric_id"`
			PicID   string      `json:"pic_id"`
			Artist  []string    `json:"artist"`
		}
		if err := json.Unmarshal(b, &items); err != nil {
			return nil, err
		}
		if items == nil {
			return nil, fmt.Errorf("无效列表")
		}
		for _, s := range items {
			sid := s.ID.String()
			lyric := s.LyricID.String()
			if lyric == "" {
				lyric = sid
			}
			id := strings.Join([]string{s.Source, sid, s.Sign, lyric, s.PicID}, "#")
			out = append(out, track{s.Name, strings.Join(s.Artist, "/"), s.Album, 0, 0, id})
		}
	default:
		return nil, fmt.Errorf("未知音源")
	}
	return out, nil
}
func searchSource(ctx context.Context, src int, key string, limit int) ([]track, error) {
	q := url.QueryEscape(key)
	n := strconv.Itoa(limit)
	var endpoint string
	var body io.Reader
	switch src {
	case 0:
		endpoint = "https://www.kuwo.cn/search/searchMusicBykeyWord?vipver=1&client=kt&ft=music&cluster=0&strategy=2012&encoding=utf8&rformat=json&mobi=1&issubtitle=1&show_copyright_off=1&pn=0&rn=" + n + "&all=" + q
	case 1:
		endpoint = "https://music.163.com/api/search/get?s=" + q + "&type=1&offset=0&limit=" + n
	case 2:
		endpoint = "https://songsearch.kugou.com/song_search_v2?keyword=" + q + "&page=1&pagesize=" + n + "&showtype=1&platform=WebFilter"
	case 3:
		endpoint = "https://u.y.qq.com/cgi-bin/musicu.fcg"
		payload, err := json.Marshal(map[string]any{
			"comm": map[string]any{"ct": 19, "format": "json"},
			qqKey:  map[string]any{"module": "music.search.SearchCgiService", "method": "DoSearchForQQMusicDesktop", "param": map[string]any{"query": key, "num_per_page": limit, "page_num": 1, "search_type": 0, "highlight": 0}}})
		if err != nil {
			return nil, err
		}
		body = bytes.NewReader(payload)
	case 5:
		endpoint = "https://yinyueku.cn/api.php"
		body = strings.NewReader("types=search&count=" + n + "&pages=1&name=" + q)
	default:
		return nil, fmt.Errorf("未知音源")
	}
	method := "GET"
	if body != nil {
		method = "POST"
	}
	req, err := http.NewRequestWithContext(ctx, method, endpoint, body)
	if err != nil {
		return nil, err
	}
	if src == 3 {
		req.Header.Set("Content-Type", "application/json")
		req.Header.Set("Referer", "https://y.qq.com/")
	}
	if src == 5 {
		req.Header.Set("Content-Type", "application/x-www-form-urlencoded")
	}
	resp, err := httpDo(req, 0)
	if err != nil {
		return nil, err
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("HTTP %d", resp.StatusCode)
	}
	b, err := io.ReadAll(io.LimitReader(resp.Body, 8<<20))
	if err != nil {
		return nil, err
	}
	if src == 3 {
		tracks, err := decodeTracks(src, b)
		if err == nil && len(tracks) > 0 {
			return tracks, nil
		}
		return searchQQSmartbox(ctx, key, limit)
	}
	return decodeTracks(src, b)
}

func searchQQSmartbox(ctx context.Context, key string, limit int) ([]track, error) {
	endpoint := "https://c.y.qq.com/splcloud/fcgi-bin/smartbox_new.fcg?format=json&key=" + url.QueryEscape(key)
	req, err := http.NewRequestWithContext(ctx, "GET", endpoint, nil)
	if err != nil {
		return nil, err
	}
	req.Header.Set("Referer", "https://y.qq.com/")
	resp, err := httpDo(req, 0)
	if err != nil {
		return nil, err
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("HTTP %d", resp.StatusCode)
	}
	var v struct {
		Data struct {
			Song struct {
				Itemlist []struct {
					Mid, Name, Singer string
				}
			}
		}
	}
	if err := json.NewDecoder(io.LimitReader(resp.Body, 2<<20)).Decode(&v); err != nil {
		return nil, err
	}
	var out []track
	for _, s := range v.Data.Song.Itemlist {
		if s.Mid == "" {
			continue
		}
		out = append(out, track{s.Name, s.Singer, "", 0, 0, s.Mid + "#M800"})
		if len(out) >= limit {
			break
		}
	}
	if len(out) == 0 {
		return nil, fmt.Errorf("QQ 搜索无结果")
	}
	return out, nil
}

type result struct {
	tracks []track
	err    error
}

var pending chan [6]result
var completed atomic.Int32

//export completedSources
func completedSources() C.int { return C.int(completed.Load()) }

var searchErrMu sync.Mutex
var lastSearchErr string

//export searchErrors
func searchErrors(buf *C.WCHAR, cap C.int) C.int {
	searchErrMu.Lock()
	msg := lastSearchErr
	searchErrMu.Unlock()
	if msg == "" {
		return 0
	}
	copyWide(buf, cap, msg)
	return C.int(len([]rune(msg)))
}

//export startSearch
func startSearch(ptr *C.WCHAR, length, mask, limit C.int) {
	key := string(utf16.Decode(unsafe.Slice((*uint16)(unsafe.Pointer(ptr)), int(length))))
	pending = make(chan [6]result, 1)
	completed.Store(0)
	go func(ch chan [6]result) {
		ctx, cancel := context.WithTimeout(context.Background(), 12*time.Second)
		defer cancel()
		var results [6]result
		var wg sync.WaitGroup
		for i := range results {
			if int(mask)&(1<<i) == 0 {
				continue
			}
			wg.Add(1)
			go func(src int) {
				defer wg.Done()
				results[src].tracks, results[src].err = searchSource(ctx, src, key, int(limit))
				completed.Add(1)
			}(i)
		}
		wg.Wait()
		ch <- results
	}(pending)
}
func wide(s string) *C.WCHAR { return (*C.WCHAR)(unsafe.Pointer(&utf16.Encode([]rune(s + "\x00"))[0])) }

//export pollSearch
func pollSearch() C.int {
	select {
	case results := <-pending:
		var failed C.int
		var next []mediaItem
		var errs []string
		for i, r := range results {
			if r.err != nil {
				failed |= 1 << i
				errs = append(errs, fmt.Sprintf("%d:%v", i, r.err))
				continue
			}
			for _, t := range r.tracks {
				if len(next) >= 500 {
					break
				}
				if strings.TrimSpace(t.Title) == "" {
					continue
				}
				next = append(next, mediaItem{track: t, source: i})
				C.acceptTrack(C.int(i), wide(t.Title), wide(t.Artist), wide(t.Album), C.int(t.Seconds), C.int(t.Bytes))
			}
		}
		if len(next) > 0 || failed == 0 {
			catalog = next
		}
		searchErrMu.Lock()
		lastSearchErr = strings.Join(errs, " | ")
		searchErrMu.Unlock()
		return failed
	default:
		return -1
	}
}
