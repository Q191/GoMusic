package main

/*
#include "platform.h"
void acceptTrack(int source, WCHAR *name, WCHAR *artist, WCHAR *album, int seconds, int bytes);
*/
import "C"
import (
	"bytes"
	"context"
	"crypto/md5"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"strconv"
	"strings"
	"sync"
	"sync/atomic"
	"time"
	"unicode/utf16"
	"unsafe"
)

type mediaItem struct {
	track
	source                 int
	cachedPath, cachedLink string
	cachedExt              string
}

var catalog []mediaItem

type grant struct {
	URL  string
	Ext  string
	Size int64
}

func audioHeaders(src int) http.Header {
	h := http.Header{}
	h.Set("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/134.0.0.0 Safari/537.36")
	switch src {
	case 0:
		h.Set("Referer", "https://www.kuwo.cn/")
	case 1:
		h.Set("Referer", "https://music.163.com/")
		h.Set("Cookie", "os=pc; appver=2.9.7")
	case 2:
		h.Set("Referer", "https://www.kugou.com/")
	case 3:
		h.Set("Referer", "https://y.qq.com/")
		h.Set("Origin", "https://y.qq.com")
	case 5:
		h.Set("Referer", "http://yinyueku.cn/")
	}
	return h
}

func fetchMedia(ctx context.Context, method, endpoint string, body io.Reader, src int) ([]byte, error) {
	req, err := http.NewRequestWithContext(ctx, method, endpoint, body)
	if err != nil {
		return nil, err
	}
	for k, values := range audioHeaders(src) {
		for _, v := range values {
			req.Header.Add(k, v)
		}
	}
	if body != nil {
		if src == 3 {
			req.Header.Set("Content-Type", "application/json")
		} else if src == 5 {
			req.Header.Set("Content-Type", "application/x-www-form-urlencoded")
		}
	}
	resp, err := httpDo(req, 20*time.Second)
	if err != nil {
		return nil, fmt.Errorf("请求音源接口失败: %v", err)
	}
	defer resp.Body.Close()
	if resp.StatusCode != 200 {
		return nil, fmt.Errorf("音源接口 HTTP %d", resp.StatusCode)
	}
	return io.ReadAll(io.LimitReader(resp.Body, 2<<20))
}

func extFromURL(raw, fallback string) string {
	u, err := url.Parse(raw)
	if err == nil {
		e := strings.TrimPrefix(strings.ToLower(filepath.Ext(u.Path)), ".")
		switch e {
		case "mp3", "flac", "m4a", "aac", "ogg", "wav":
			return e
		}
	}
	fallback = strings.ToLower(strings.TrimPrefix(fallback, "."))
	if fallback == "" {
		return "mp3"
	}
	return fallback
}

func resolveNetease(ctx context.Context, id string) (grant, error) {
	var g grant
	if _, err := strconv.ParseUint(id, 10, 64); err != nil {
		return g, fmt.Errorf("缺少网易云歌曲编号")
	}
	endpoint := "https://music.163.com/api/song/enhance/player/url/v1?ids=%5B" + id + "%5D&level=exhigh&encodeType=mp3"
	b, err := fetchMedia(ctx, "GET", endpoint, nil, 1)
	if err != nil {
		return g, err
	}
	var v struct {
		Code int `json:"code"`
		Data []struct {
			URL           string          `json:"url"`
			Type          string          `json:"type"`
			Size          int64           `json:"size"`
			Code          int             `json:"code"`
			FreeTrialInfo json.RawMessage `json:"freeTrialInfo"`
		} `json:"data"`
	}
	if err := json.Unmarshal(b, &v); err != nil {
		return g, fmt.Errorf("网易云取链响应无效")
	}
	if len(v.Data) != 1 || v.Data[0].Code != 200 || !strings.HasPrefix(v.Data[0].URL, "http") {
		return g, fmt.Errorf("网易云未返回可播放直链（可能需要登录或歌曲受限）")
	}
	d := v.Data[0]
	if len(d.FreeTrialInfo) > 0 && string(d.FreeTrialInfo) != "null" {
		return g, fmt.Errorf("网易云仅返回试听片段，无法完整播放")
	}
	g.URL = d.URL
	g.Ext = extFromURL(g.URL, d.Type)
	g.Size = d.Size
	return g, nil
}

func resolveKuwo(ctx context.Context, id string) (grant, error) {
	var g grant
	id = strings.TrimPrefix(id, "MUSIC_")
	if _, err := strconv.ParseUint(id, 10, 64); err != nil {
		return g, fmt.Errorf("缺少酷我歌曲编号")
	}
	sources := []string{
		"kwplayercar_ar_6.0.1.0_apk_keluze.apk",
		"kwplayer_ar_4.4.2.7_B_nuoweida_vh.apk",
		"kwplayerhd_ar_4.3.0.8_tianbao_T1A_qirui.apk",
		"kwplayercar_ar_6.0.0.9_B_jiakong_vh.apk",
	}
	for _, br := range []string{"320kmp3", "2000kflac"} {
		for _, source := range sources {
			endpoint := "http://nmobi.kuwo.cn/mobi.s?f=web&type=convert_url_with_sign&br=" + br +
				"&rid=" + id + "&source=" + url.QueryEscape(source) + "&user=0"
			b, err := fetchMedia(ctx, "GET", endpoint, nil, 0)
			if err != nil {
				continue
			}
			var v struct {
				Code int `json:"code"`
				Data struct {
					URL     string `json:"url"`
					Format  string `json:"format"`
					Bitrate int    `json:"bitrate"`
				} `json:"data"`
			}
			if json.Unmarshal(b, &v) != nil || v.Code != 200 || v.Data.Bitrate <= 1 || !strings.HasPrefix(v.Data.URL, "http") {
				continue
			}
			format := strings.ToLower(v.Data.Format)
			switch format {
			case "mp3", "flac", "ogg":
			default:
				continue
			}
			g.URL = v.Data.URL
			g.Ext = extFromURL(g.URL, format)
			return g, nil
		}
	}
	return g, fmt.Errorf("酷我取直链失败（付费或版权受限）")
}

func resolveKugou(ctx context.Context, hash string) (grant, error) {
	var g grant
	if len(hash) != 32 {
		return g, fmt.Errorf("缺少酷狗文件哈希")
	}
	if _, err := hex.DecodeString(hash); err != nil {
		return g, fmt.Errorf("酷狗文件哈希无效")
	}
	sum := md5.Sum([]byte(hash + "kgcloudv2"))
	key := hex.EncodeToString(sum[:])
	endpoint := "https://trackercdn.kugou.com/i/v2/?cdnBackup=1&behavior=download&pid=1&cmd=21&appid=1001&hash=" +
		url.QueryEscape(hash) + "&key=" + key
	b, err := fetchMedia(ctx, "GET", endpoint, nil, 2)
	if err != nil {
		return g, err
	}
	var v struct {
		Status int      `json:"status"`
		Error  string   `json:"error"`
		URLs   []string `json:"mp3Url"`
	}
	if err := json.Unmarshal(b, &v); err != nil {
		return g, fmt.Errorf("酷狗取链响应无效")
	}
	if v.Status != 1 {
		return g, fmt.Errorf("酷狗未授权下载（付费或版权受限）")
	}
	for _, link := range v.URLs {
		if strings.HasPrefix(link, "http") {
			g.URL = link
			g.Ext = extFromURL(link, "mp3")
			return g, nil
		}
	}
	return g, fmt.Errorf("酷狗未返回下载直链")
}

func qqComm() map[string]any {
	return map[string]any{
		"ct": 19, "cv": 13020508, "v": 13020508,
		"QIMEI36": qqFallbackQ36, "tmeAppID": "qqmusic",
		"format": "json", "inCharset": "-utf-8", "outCharset": "-utf-8", "uid": "3931641530",
	}
}

func qqVkey(ctx context.Context, mid, prefix string) (string, error) {
	ext := "mp3"
	if prefix == "F000" {
		ext = "flac"
	} else if prefix == "O600" {
		ext = "ogg"
	}
	filename := prefix + mid + "." + ext
	param := map[string]any{
		"guid": "1000000000", "songmid": []string{mid}, "songtype": []int{0},
		"uin": "0", "loginflag": 1, "platform": "20", "filename": []string{filename},
	}
	body, err := json.Marshal(map[string]any{
		"comm": qqComm(),
		"music.vkey.GetVkey.UrlGetVkey": map[string]any{
			"module": "music.vkey.GetVkey", "method": "UrlGetVkey", "param": param,
		},
	})
	if err != nil {
		return "", err
	}
	b, err := fetchMedia(ctx, "POST", "https://u.y.qq.com/cgi-bin/musicu.fcg", bytes.NewReader(body), 3)
	if err != nil {
		return "", err
	}
	var v struct {
		Module struct {
			Code int `json:"code"`
			Data struct {
				SIP        []string `json:"sip"`
				Midurlinfo []struct {
					Purl string `json:"purl"`
				} `json:"midurlinfo"`
			} `json:"data"`
		} `json:"music.vkey.GetVkey.UrlGetVkey"`
	}
	if err := json.Unmarshal(b, &v); err != nil {
		return "", fmt.Errorf("QQ 取链响应无效")
	}
	if len(v.Module.Data.SIP) == 0 || len(v.Module.Data.Midurlinfo) == 0 || v.Module.Data.Midurlinfo[0].Purl == "" {
		return "", fmt.Errorf("QQ 官方未返回直链（code %d）", v.Module.Code)
	}
	return v.Module.Data.SIP[0] + v.Module.Data.Midurlinfo[0].Purl, nil
}

func qqFallbackURL(ctx context.Context, mid string) (string, error) {
	// Same fallback ladder as the original project when QQ's anonymous vkey endpoint is rate limited.
	for _, quality := range []int{8, 6, 14, 13, 11, 10, 9} {
		endpoint := "https://api.vkeys.cn/music/tencent/song/link?mid=" + url.QueryEscape(mid) + "&quality=" + strconv.Itoa(quality)
		b, err := fetchMedia(ctx, "GET", endpoint, nil, 3)
		if err != nil {
			continue
		}
		var v struct {
			Code int `json:"code"`
			Data struct {
				URL string `json:"url"`
			} `json:"data"`
		}
		if json.Unmarshal(b, &v) == nil && strings.HasPrefix(v.Data.URL, "http") {
			return v.Data.URL, nil
		}
	}
	return "", fmt.Errorf("QQ 取直链失败")
}

func resolveQQ(ctx context.Context, id string) (grant, error) {
	var g grant
	parts := strings.SplitN(id, "#", 2)
	mid := parts[0]
	prefix := "M800"
	if len(parts) == 2 && parts[1] != "" {
		prefix = parts[1]
	}
	if mid == "" {
		return g, fmt.Errorf("缺少 QQ 音乐 songmid")
	}
	tried := map[string]bool{}
	var order []string
	if prefix != "" {
		order = append(order, prefix)
	}
	order = append(order, "M800", "M500")
	var lastErr error
	for _, p := range order {
		if tried[p] {
			continue
		}
		tried[p] = true
		link, err := qqVkey(ctx, mid, p)
		if err == nil && link != "" {
			g.URL = link
			g.Ext = extFromURL(link, map[string]string{"F000": "flac", "O600": "ogg"}[p])
			return g, nil
		}
		if err != nil {
			lastErr = err
		}
	}
	link, err := qqFallbackURL(ctx, mid)
	if err == nil && link != "" {
		g.URL = link
		g.Ext = extFromURL(link, "mp3")
		return g, nil
	}
	if lastErr != nil {
		return g, fmt.Errorf("QQ 音乐：%v", lastErr)
	}
	return g, fmt.Errorf("QQ 音乐取直链失败")
}

func resolveYinyueku(ctx context.Context, compound string) (grant, error) {
	var g grant
	parts := strings.Split(compound, "#")
	for len(parts) < 5 {
		parts = append(parts, "")
	}
	usrc, sid, sign := parts[0], parts[1], parts[2]
	if usrc == "" || sid == "" {
		return g, fmt.Errorf("音乐库条目缺少取链签名")
	}
	form := url.Values{"types": {"url"}, "id": {sid}, "source": {usrc}, "sign": {sign}}
	b, err := fetchMedia(ctx, "POST", "http://yinyueku.cn/api.php", strings.NewReader(form.Encode()), 5)
	if err != nil {
		return g, err
	}
	var v struct {
		URL string `json:"url"`
	}
	link := ""
	if json.Unmarshal(b, &v) == nil {
		link = strings.TrimSpace(v.URL)
	}
	if !strings.HasPrefix(link, "http") {
		raw := strings.TrimSpace(string(b))
		if strings.HasPrefix(raw, "http") {
			link = raw
		}
	}
	if !strings.HasPrefix(link, "http") {
		return g, fmt.Errorf("音乐库未返回直链")
	}
	g.URL = link
	g.Ext = extFromURL(link, "mp3")
	return g, nil
}

func resolveSource(ctx context.Context, item mediaItem) (grant, error) {
	switch item.source {
	case 0:
		return resolveKuwo(ctx, item.ID)
	case 1:
		return resolveNetease(ctx, item.ID)
	case 2:
		return resolveKugou(ctx, item.ID)
	case 3:
		return resolveQQ(ctx, item.ID)
	case 5:
		return resolveYinyueku(ctx, item.ID)
	}
	return grant{}, fmt.Errorf("该音源暂不支持取链")
}

type transfer struct {
	cancel        context.CancelFunc
	percent       atomic.Int32
	mu            sync.Mutex
	path, message string
	temporary     bool
}

var transfers [501]*transfer
var transfersMu sync.Mutex

func (t *transfer) fail(err error) {
	t.mu.Lock()
	t.message = err.Error()
	t.mu.Unlock()
	t.percent.Store(-1)
}

func (t *transfer) done(path string, temporary bool) {
	t.mu.Lock()
	t.path = path
	t.temporary = temporary
	t.mu.Unlock()
	t.percent.Store(100)
}

func safeBase(s string) string {
	s = strings.Map(func(r rune) rune {
		if r < 32 || strings.ContainsRune(`<>:"/\|?*`, r) {
			return '_'
		}
		return r
	}, s)
	s = strings.TrimRight(s, ". ")
	if s == "" {
		s = "track"
	}
	return s
}

func readWide(p *C.WCHAR) string {
	n := C.lstrlenW(p)
	return string(utf16.Decode(unsafe.Slice((*uint16)(unsafe.Pointer(p)), int(n))))
}

func putWide(p *C.WCHAR, s string) { C.lstrcpynW(p, wide(s), 260) }

//export loadCachedSongs
func loadCachedSongs() C.int {
	catalog = nil
	entries := loadCachedMedia(appCfg.Cache)
	n := 0
	for _, e := range entries {
		if n >= 500 {
			break
		}
		item := e.Item
		item.cachedPath = e.Path
		item.cachedLink = e.Link
		item.cachedExt = e.Ext
		catalog = append(catalog, item)
		C.acceptTrack(C.int(item.source), wide(item.Title), wide(item.Artist), wide(item.Album), C.int(item.Seconds), C.int(item.Bytes))
		n++
	}
	return C.int(n)
}

//export dropCachedSong
func dropCachedSong(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(catalog) {
		return 0
	}
	item := &catalog[i]
	if item.cachedPath == "" {
		return 0
	}
	hash := filepath.Base(item.cachedPath)
	cfgMu.Lock()
	var kept []cacheEntry
	removed := false
	for _, e := range appCfg.Songs {
		if e.Hash == hash {
			removed = true
			continue
		}
		kept = append(kept, e)
	}
	appCfg.Songs = kept
	cfgMu.Unlock()
	if removed {
		cfgSave()
	}
	os.Remove(item.cachedPath)
	item.cachedPath = ""
	return 1
}

//export officialPage
func officialPage(index C.int, p *C.WCHAR) {
	item := catalog[index]
	id := url.PathEscape(item.ID)
	pages := []string{
		"https://www.kuwo.cn/play_detail/" + id,
		"https://music.163.com/song?id=" + id,
		"https://www.kugou.com/song/#mixsongid=" + id,
		"https://y.qq.com/n/ryqq/songDetail/" + strings.SplitN(id, "#", 2)[0],
		"",
		"https://yinyueku.cn/",
	}
	putWide(p, pages[item.source])
}

var playHistory []mediaItem

func recordHistory(item mediaItem, cachePath, ext string) {
	item.cachedPath = cachePath
	item.cachedLink = ""
	if ext != "" {
		item.cachedExt = ext
	}
	for i := range playHistory {
		if playHistory[i].source == item.source && playHistory[i].ID == item.ID {
			playHistory[i] = item
			return
		}
	}
	playHistory = append(playHistory, item)
}

//export historyCount
func historyCount() C.int {
	return C.int(len(playHistory))
}

//export historyMeta
func historyMeta(index C.int, src *C.int, title, artist, album *C.WCHAR, seconds *C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(playHistory) {
		return 0
	}
	it := playHistory[i]
	if src != nil {
		*src = C.int(it.source)
	}
	if seconds != nil {
		*seconds = C.int(it.Seconds)
	}
	if title != nil {
		putWide(title, it.Title)
	}
	if artist != nil {
		putWide(artist, it.Artist)
	}
	if album != nil {
		putWide(album, it.Album)
	}
	return 1
}

//export historyActivate
func historyActivate(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(playHistory) {
		return -1
	}
	it := playHistory[i]
	for j := range catalog {
		if catalog[j].source == it.source && catalog[j].ID == it.ID {
			catalog[j] = it
			return C.int(j)
		}
	}
	catalog = append(catalog, it)
	return C.int(len(catalog) - 1)
}

func downloadedInOutput(title, artist string) bool {
	dir := appCfg.Output
	if dir == "" {
		dir = filepath.Join(exeDir, "download")
	}
	bases := []string{safeBase(title + " - " + artist), safeBase(artist + " - " + title)}
	for _, base := range bases {
		for _, ext := range []string{"mp3", "flac", "ogg", "m4a", "aac", "wav"} {
			if info, err := os.Stat(filepath.Join(dir, base+"."+ext)); err == nil && info.Size() > 0 {
				return true
			}
		}
	}
	return false
}

//export songDownloaded
func songDownloaded(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(catalog) {
		return 0
	}
	it := catalog[i]
	if downloadedInOutput(it.Title, it.Artist) {
		return 1
	}
	return 0
}

//export historyDownloaded
func historyDownloaded(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(playHistory) {
		return 0
	}
	it := playHistory[i]
	if downloadedInOutput(it.Title, it.Artist) {
		return 1
	}
	return 0
}

func cacheExistsForItem(it mediaItem) bool {
	if it.cachedPath != "" {
		if info, err := os.Stat(it.cachedPath); err == nil && info.Size() > 0 {
			return true
		}
	}
	dir := appCfg.Cache
	if dir == "" {
		dir = filepath.Join(exeDir, "cache")
	}
	key := cacheIdentity(it, it.cachedLink)
	if info, err := os.Stat(cacheFile(dir, key, false)); err == nil && info.Size() > 0 {
		return true
	}
	return false
}

func removeCacheForItem(it mediaItem) bool {
	dir := appCfg.Cache
	if dir == "" {
		dir = filepath.Join(exeDir, "cache")
	}
	key := cacheIdentity(it, it.cachedLink)
	hash := cacheHash(key)
	removed := false
	paths := []string{filepath.Join(dir, hash), filepath.Join(dir, hash+".lrc")}
	if it.cachedPath != "" && it.cachedPath != paths[0] {
		paths = append(paths, it.cachedPath, it.cachedPath+".lrc")
	}
	for _, p := range paths {
		if err := os.Remove(p); err == nil {
			removed = true
		}
	}
	cfgMu.Lock()
	kept := appCfg.Songs[:0]
	changed := false
	for _, e := range appCfg.Songs {
		if e.Hash == hash {
			changed = true
			continue
		}
		kept = append(kept, e)
	}
	appCfg.Songs = kept
	cfgMu.Unlock()
	if changed {
		cfgSave()
	}
	for j := range catalog {
		if catalog[j].source == it.source && catalog[j].ID == it.ID {
			catalog[j].cachedPath = ""
		}
	}
	return removed || changed
}

func removeOutputForItem(it mediaItem) bool {
	dir := appCfg.Output
	if dir == "" {
		dir = filepath.Join(exeDir, "download")
	}
	bases := []string{safeBase(it.Title + " - " + it.Artist), safeBase(it.Artist + " - " + it.Title)}
	removed := false
	for _, base := range bases {
		for _, ext := range []string{"mp3", "flac", "ogg", "m4a", "aac", "wav"} {
			if err := os.Remove(filepath.Join(dir, base+"."+ext)); err == nil {
				removed = true
			}
		}
	}
	return removed
}

func removeHistoryMatching(it mediaItem) {
	kept := playHistory[:0]
	for _, h := range playHistory {
		if h.source == it.source && h.ID == it.ID {
			continue
		}
		kept = append(kept, h)
	}
	playHistory = kept
}

//export deleteCatalogSong
func deleteCatalogSong(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(catalog) {
		return 0
	}
	it := catalog[i]
	removeCacheForItem(it)
	removeOutputForItem(it)
	removeHistoryMatching(it)
	return 1
}

//export deleteHistorySong
func deleteHistorySong(index C.int) C.int {
	i := int(index)
	if i < 0 || i >= len(playHistory) {
		return 0
	}
	it := playHistory[i]
	removeCacheForItem(it)
	removeOutputForItem(it)
	playHistory = append(playHistory[:i], playHistory[i+1:]...)
	return 1
}

//export beginMedia
func beginMedia(index, slot C.int, folder *C.WCHAR, reverse C.int) {
	if int(index) < 0 || int(index) >= len(catalog) {
		return
	}
	beginMediaItem(catalog[index], int(slot), readWide(folder), int(reverse))
}

func beginMediaItem(item mediaItem, slot int, dir string, reverse int) {
	if dir == "" {
		dir = "."
	}
	if err := os.MkdirAll(dir, 0755); err != nil {
		t := &transfer{}
		t.fail(fmt.Errorf("无法创建目录: %v", err))
		transfersMu.Lock()
		transfers[slot] = t
		transfersMu.Unlock()
		return
	}
	ctx, cancel := context.WithTimeout(context.Background(), 30*time.Minute)
	t := &transfer{cancel: cancel, percent: atomic.Int32{}}
	t.percent.Store(0)
	transfersMu.Lock()
	if old := transfers[slot]; old != nil && old.cancel != nil {
		old.cancel()
	}
	transfers[slot] = t
	transfersMu.Unlock()
	go func() {
		defer cancel()
		var g grant
		directCache := ""
		if item.cachedPath != "" {
			if info, statErr := os.Stat(item.cachedPath); statErr == nil && info.Size() > 0 && validAudioFile(item.cachedPath) {
				directCache = item.cachedPath
				g = grant{URL: item.cachedLink, Ext: item.cachedExt, Size: info.Size()}
			} else {
				item.cachedPath = ""
			}
		}
		if g.Ext == "" {
			var err error
			g, err = resolveSource(ctx, item)
			if err != nil {
				t.fail(err)
				return
			}
		}
		if g.Ext == "" {
			g.Ext = "mp3"
		}
		key := cacheIdentity(item, g.URL)
		if slot == 500 {
			if dir == "" {
				dir = appCfg.Cache
			}
			if err := cacheEnsureDir(dir); err != nil {
				t.fail(fmt.Errorf("无法创建缓存目录: %v", err))
				return
			}
			if directCache != "" {
				touchAccess(directCache)
				setActiveCache(directCache)
				recordHistory(item, directCache, g.Ext)
				t.done(directCache, false)
				return
			}
			cachePath, hit := cacheHit(dir, key, false)
			if hit {
				touchAccess(cachePath)
				setActiveCache(cachePath)
				if info, statErr := os.Stat(cachePath); statErr == nil {
					recordCacheEntry(dir, key, item, g.Ext, info.Size())
				}
				recordHistory(item, cachePath, g.Ext)
				t.done(cachePath, false)
				return
			}
			tmp := cachePath + fmt.Sprintf(".tmp-%d", os.Getpid())
			_, err := downloadRange(ctx, g.URL, tmp, audioHeaders(item.source), func(got, total int64) {
				if total > 0 {
					t.percent.Store(int32(got * 99 / total))
				}
			})
			if err != nil {
				os.Remove(tmp)
				t.fail(err)
				return
			}
			if err := os.Rename(tmp, cachePath); err != nil {
				os.Remove(tmp)
				if _, statErr := os.Stat(cachePath); statErr != nil {
					t.fail(fmt.Errorf("无法写入缓存: %v", err))
					return
				}
			}
			touchAccess(cachePath)
			setActiveCache(cachePath)
			size := int64(0)
			if info, statErr := os.Stat(cachePath); statErr == nil {
				size = info.Size()
			}
			recordCacheEntry(dir, key, item, g.Ext, size)
			recordHistory(item, cachePath, g.Ext)
			cacheEnforce(dir, currentActiveCache())
			t.done(cachePath, false)
			return
		}
		base := item.Title + " - " + item.Artist
		if reverse != 0 {
			base = item.Artist + " - " + item.Title
		}
		base = safeBase(base)
		finalPath := filepath.Join(dir, base+"."+g.Ext)
		if info, err := os.Stat(finalPath); err == nil {
			if g.Size > 0 && info.Size() == g.Size {
				t.done(finalPath, false)
				return
			}
			t.fail(fmt.Errorf("同名文件已存在，未覆盖：%s", filepath.Base(finalPath)))
			return
		}
		cacheBase := safeBase(item.Artist + " - " + item.Title)
		cacheFinal := filepath.Join(dir, cacheBase+"."+g.Ext)
		cachePath := directCache
		hit := cachePath != ""
		if !hit {
			cachePath, hit = cacheHit(appCfg.Cache, key, false)
		}
		if hit {
			if info, err := os.Stat(cacheFinal); err == nil {
				if g.Size > 0 && info.Size() == g.Size {
					t.done(cacheFinal, false)
					return
				}
				t.fail(fmt.Errorf("同名文件已存在，未覆盖：%s", filepath.Base(cacheFinal)))
				return
			}
			if err := copyCachedFile(cachePath, cacheFinal); err != nil {
				t.fail(fmt.Errorf("从缓存保存失败: %v", err))
				return
			}
			go saveLyricsSidecar(item, cacheFinal)
			t.done(cacheFinal, false)
			return
		}
		partPath := filepath.Join(dir, base+"."+g.Ext+".part")
		got, err := downloadRange(ctx, g.URL, partPath, audioHeaders(item.source), func(got, total int64) {
			if total > 0 {
				t.percent.Store(int32(got * 100 / total))
			} else if got > 0 {
				t.percent.Store(1)
			}
		})
		if err != nil {
			t.fail(err)
			return
		}
		if g.Size > 0 && got != g.Size {
			t.fail(fmt.Errorf("文件大小不符（%d / %d）", got, g.Size))
			return
		}
		if err := os.Rename(partPath, finalPath); err != nil {
			t.fail(fmt.Errorf("无法保存文件: %v", err))
			return
		}
		go saveLyricsSidecar(item, finalPath)
		t.done(finalPath, false)
	}()
}

func saveLyricsSidecar(item mediaItem, audioPath string) {
	if !appCfg.Lyric {
		return
	}
	lines := fetchLyrics(item)
	if len(lines) == 0 {
		return
	}
	var sb strings.Builder
	for _, ln := range lines {
		ms := ln.Time
		if ms < 0 {
			ms = 0
		}
		fmt.Fprintf(&sb, "[%02d:%02d.%02d]%s\n", ms/60000, (ms/1000)%60, (ms%1000)/10, ln.Text)
	}
	lrcPath := strings.TrimSuffix(audioPath, filepath.Ext(audioPath)) + ".lrc"
	tmp := lrcPath + fmt.Sprintf(".tmp-%d", os.Getpid())
	if os.WriteFile(tmp, []byte(sb.String()), 0666) == nil {
		if os.Rename(tmp, lrcPath) != nil {
			os.Remove(tmp)
		}
	}
}

//export beginLyricsDownload
func beginLyricsDownload(index, slot C.int, folder *C.WCHAR, reverse C.int) {
	if int(index) < 0 || int(index) >= len(catalog) {
		return
	}
	item := catalog[index]
	dir := readWide(folder)
	if dir == "" {
		dir = "."
	}
	if err := os.MkdirAll(dir, 0755); err != nil {
		t := &transfer{}
		t.fail(fmt.Errorf("无法创建目录: %v", err))
		transfersMu.Lock()
		transfers[slot] = t
		transfersMu.Unlock()
		return
	}
	_, cancel := context.WithCancel(context.Background())
	t := &transfer{cancel: cancel, percent: atomic.Int32{}}
	t.percent.Store(0)
	transfersMu.Lock()
	if old := transfers[slot]; old != nil && old.cancel != nil {
		old.cancel()
	}
	transfers[slot] = t
	transfersMu.Unlock()
	go func() {
		defer cancel()
		lines := fetchLyrics(item)
		if len(lines) == 0 {
			t.fail(fmt.Errorf("未获取到歌词"))
			return
		}
		base := item.Title + " - " + item.Artist
		if reverse != 0 {
			base = item.Artist + " - " + item.Title
		}
		base = safeBase(base)
		var sb strings.Builder
		for _, ln := range lines {
			ms := ln.Time
			if ms < 0 {
				ms = 0
			}
			fmt.Fprintf(&sb, "[%02d:%02d.%02d]%s\n", ms/60000, (ms/1000)%60, (ms%1000)/10, ln.Text)
		}
		finalPath := filepath.Join(dir, base+".lrc")
		tmp := finalPath + fmt.Sprintf(".tmp-%d", os.Getpid())
		if err := os.WriteFile(tmp, []byte(sb.String()), 0666); err != nil {
			t.fail(err)
			return
		}
		if err := os.Rename(tmp, finalPath); err != nil {
			os.Remove(tmp)
			t.fail(err)
			return
		}
		t.done(finalPath, false)
	}()
}

//export mediaStatus
func mediaStatus(slot C.int, p *C.WCHAR) C.int {
	transfersMu.Lock()
	t := transfers[slot]
	transfersMu.Unlock()
	if t == nil {
		return -2
	}
	n := t.percent.Load()
	t.mu.Lock()
	if n < 0 {
		putWide(p, t.message)
	} else if n == 100 {
		putWide(p, t.path)
	}
	t.mu.Unlock()
	return C.int(n)
}

//export releaseMedia
func releaseMedia(slot C.int) {
	transfersMu.Lock()
	t := transfers[slot]
	transfers[slot] = nil
	transfersMu.Unlock()
	if t == nil {
		return
	}
	if t.cancel != nil {
		t.cancel()
	}
	if slot == 500 {
		t.mu.Lock()
		if t.path != "" && currentActiveCache() == t.path {
			setActiveCache("")
		}
		t.mu.Unlock()
	}
}
