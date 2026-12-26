package main

import (
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"sort"
	"sync"
	"time"
)

var cacheLimit = int64(1 << 30)

var cacheMu sync.Mutex
var activeCachePath string

type cacheEntry struct {
	Hash    string `json:"hash"`
	Link    string `json:"link"`
	Source  int    `json:"source"`
	ID      string `json:"id"`
	Title   string `json:"title"`
	Artist  string `json:"artist"`
	Album   string `json:"album"`
	Seconds int    `json:"seconds"`
	Bytes   int64  `json:"bytes"`
	Ext     string `json:"ext"`
}

type cachedMedia struct {
	Item   mediaItem
	Path   string
	Ext    string
	Link   string
	Access int64
}

func cacheHash(link string) string {
	sum := sha256.Sum256([]byte(link))
	return hex.EncodeToString(sum[:])
}

// Direct media URLs contain expiring signatures, so use the stable source+song
// identity as the hash input. Fall back to the URL only when no ID is available.
func cacheIdentity(item mediaItem, link string) string {
	if item.ID != "" {
		return fmt.Sprintf("%d|%s", item.source, item.ID)
	}
	return link
}

func cacheEnsureDir(dir string) error { return os.MkdirAll(dir, 0755) }

func setActiveCache(path string) {
	cacheMu.Lock()
	activeCachePath = path
	cacheMu.Unlock()
}

func currentActiveCache() string {
	cacheMu.Lock()
	defer cacheMu.Unlock()
	return activeCachePath
}

func cacheFile(dir, key string, lyric bool) string {
	name := cacheHash(key)
	if lyric {
		name += ".lrc"
	}
	return filepath.Join(dir, name)
}

func touchAccess(path string) {
	if info, err := os.Stat(path); err == nil {
		_ = os.Chtimes(path, time.Now(), info.ModTime())
	}
}

func validAudioFile(path string) bool {
	f, err := os.Open(path)
	if err != nil {
		return false
	}
	defer f.Close()
	var head [4]byte
	n, _ := f.Read(head[:])
	if n < 3 {
		return false
	}
	return string(head[:3]) == "ID3" || string(head[:4]) == "fLaC" || string(head[:4]) == "OggS" || (head[0] == 0xFF && head[1]&0xE0 == 0xE0)
}

// cacheEnforce trims only the cache directory to 1 GiB, removing the least
// recently accessed files first. keepPath is the file currently being played.
func cacheEnforce(dir, keepPath string) {
	if dir == "" {
		return
	}
	entries, err := os.ReadDir(dir)
	if err != nil {
		return
	}
	type item struct {
		path string
		size int64
		at   int64
	}
	var items []item
	var total int64
	keep := ""
	if keepPath != "" {
		keep = filepath.Clean(keepPath)
	}
	for _, e := range entries {
		if e.IsDir() {
			continue
		}
		p := filepath.Join(dir, e.Name())
		if filepath.Clean(p) == keep {
			continue
		}
		info, err := e.Info()
		if err != nil {
			continue
		}
		items = append(items, item{p, info.Size(), lastAccess(info)})
		total += info.Size()
	}
	if total <= cacheLimit {
		return
	}
	sort.Slice(items, func(i, j int) bool { return items[i].at < items[j].at })
	for _, it := range items {
		if total <= cacheLimit {
			break
		}
		if err := os.Remove(it.path); err == nil {
			total -= it.size
		}
	}
	pruneCachedSongs(dir, false)
}

func cacheHit(dir, key string, lyric bool) (string, bool) {
	p := cacheFile(dir, key, lyric)
	if info, err := os.Stat(p); err == nil && info.Size() > 0 {
		touchAccess(p)
		return p, true
	}
	return p, false
}

func copyCachedFile(src, dst string) error {
	in, err := os.Open(src)
	if err != nil {
		return err
	}
	defer in.Close()
	tmp := dst + fmt.Sprintf(".tmp-%d", os.Getpid())
	out, err := os.Create(tmp)
	if err != nil {
		return err
	}
	if _, err := io.Copy(out, in); err != nil {
		out.Close()
		os.Remove(tmp)
		return err
	}
	if err := out.Close(); err != nil {
		os.Remove(tmp)
		return err
	}
	if err := os.Rename(tmp, dst); err != nil {
		os.Remove(tmp)
		return err
	}
	return nil
}

func cacheSongList() []cacheEntry {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	out := make([]cacheEntry, len(appCfg.Songs))
	copy(out, appCfg.Songs)
	return out
}

func recordCacheEntry(dir, key string, item mediaItem, ext string, size int64) {
	if key == "" || size <= 0 {
		return
	}
	hash := cacheHash(key)
	entry := cacheEntry{
		Hash: hash, Link: item.cachedLink, Source: item.source, ID: item.ID,
		Title: item.Title, Artist: item.Artist, Album: item.Album,
		Seconds: item.Seconds, Bytes: size, Ext: ext,
	}
	cfgMu.Lock()
	updated := make([]cacheEntry, 0, len(appCfg.Songs)+1)
	for _, e := range appCfg.Songs {
		if e.Hash != hash {
			updated = append(updated, e)
		}
	}
	appCfg.Songs = append(updated, entry)
	cfgMu.Unlock()
	cfgSave()
}

func pruneCachedSongs(dir string, save bool) bool {
	cfgMu.Lock()
	var kept []cacheEntry
	changed := false
	for _, e := range appCfg.Songs {
		if e.Hash == "" {
			changed = true
			continue
		}
		p := filepath.Join(dir, e.Hash)
		info, err := os.Stat(p)
		if err != nil || info.Size() <= 0 || !validAudioFile(p) {
			changed = true
			continue
		}
		kept = append(kept, e)
	}
	appCfg.Songs = kept
	cfgMu.Unlock()
	if changed && save {
		cfgSave()
	}
	return changed
}

func loadCachedMedia(dir string) []cachedMedia {
	var out []cachedMedia
	for _, e := range cacheSongList() {
		p := filepath.Join(dir, e.Hash)
		info, err := os.Stat(p)
		if err != nil || info.Size() <= 0 || e.Title == "" || !validAudioFile(p) {
			continue
		}
		item := mediaItem{
			track:  track{Title: e.Title, Artist: e.Artist, Album: e.Album, Seconds: e.Seconds, Bytes: int(e.Bytes), ID: e.ID},
			source: e.Source, cachedPath: p, cachedLink: e.Link, cachedExt: e.Ext,
		}
		out = append(out, cachedMedia{Item: item, Path: p, Ext: e.Ext, Link: e.Link, Access: lastAccess(info)})
	}
	sort.Slice(out, func(i, j int) bool { return out[i].Access > out[j].Access })
	return out
}
