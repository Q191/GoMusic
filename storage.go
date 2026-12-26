package main

/*
#include "platform.h"
*/
import "C"
import (
	"encoding/json"
	"os"
	"path/filepath"
	"strings"
	"sync"
)

type dlHistoryEntry struct {
	Title    string `json:"title"`
	State    string `json:"state"`
	Progress int    `json:"progress"`
}

type configData struct {
	WinX, WinY, WinW, WinH int
	Maximized              bool
	Threads                int
	Lyric                  bool
	Name, Scale            int
	Cache, Output          string
	Songs                  []cacheEntry     `json:"Songs,omitempty"`
	Cols                   []int            `json:"Cols,omitempty"`
	DlHistory              []dlHistoryEntry `json:"DlHistory,omitempty"`
}

var (
	appCfg  configData
	cfgPath string
	exeDir  string
	cfgMu   sync.Mutex
)

func defaultConfig() configData {
	return configData{
		WinX: -1, WinY: -1,
		Threads: 4, Lyric: true, Scale: 1,
		Cache:  filepath.Join(exeDir, "cache"),
		Output: filepath.Join(exeDir, "download"),
	}
}

func init() {
	exe, err := os.Executable()
	if err != nil {
		exe = "."
	}
	exeDir = filepath.Dir(exe)
	base := strings.TrimSuffix(filepath.Base(exe), filepath.Ext(exe))
	cfgPath = filepath.Join(exeDir, base+".json")
	appCfg = defaultConfig()
	data, err := os.ReadFile(cfgPath)
	if err == nil {
		var loaded configData
		if json.Unmarshal(data, &loaded) == nil {
			appCfg = loaded
		}
	}
	if appCfg.Threads < 1 || appCfg.Threads > 16 {
		appCfg.Threads = 4
	}
	if appCfg.Scale < 0 || appCfg.Scale > 2 {
		appCfg.Scale = 1
	}
	if appCfg.Name < 0 || appCfg.Name > 1 {
		appCfg.Name = 0
	}
	if appCfg.Cache == "" {
		appCfg.Cache = filepath.Join(exeDir, "cache")
	}
	if appCfg.Output == "" {
		appCfg.Output = filepath.Join(exeDir, "download")
	}
	if pruneCachedSongs(appCfg.Cache, true) {
		// Invalid cached files were removed from the JSON song list.
	}
	playHistory = nil
	for _, e := range loadCachedMedia(appCfg.Cache) {
		playHistory = append(playHistory, e.Item)
	}
	go cacheEnforce(appCfg.Cache, currentActiveCache())
}

func getCfgInt(k string) int {
	switch k {
	case "win_x":
		return appCfg.WinX
	case "win_y":
		return appCfg.WinY
	case "win_w":
		return appCfg.WinW
	case "win_h":
		return appCfg.WinH
	case "win_max":
		if appCfg.Maximized {
			return 1
		}
	case "threads":
		return appCfg.Threads
	case "lyric":
		return boolInt(appCfg.Lyric)
	case "name":
		return appCfg.Name
	case "scale":
		return appCfg.Scale
	}
	return 0
}

func boolInt(b bool) int {
	if b {
		return 1
	}
	return 0
}

//export cfgGetInt
func cfgGetInt(key *C.char) C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	return C.int(getCfgInt(C.GoString(key)))
}

//export cfgSetInt
func cfgSetInt(key *C.char, val C.int) C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	k, v := C.GoString(key), int(val)
	switch k {
	case "win_x":
		appCfg.WinX = v
	case "win_y":
		appCfg.WinY = v
	case "win_w":
		appCfg.WinW = v
	case "win_h":
		appCfg.WinH = v
	case "win_max":
		appCfg.Maximized = v != 0
	case "threads":
		appCfg.Threads = v
	case "lyric":
		appCfg.Lyric = v != 0
	case "name":
		appCfg.Name = v
	case "scale":
		appCfg.Scale = v
	default:
		return 0
	}
	return 1
}

func copyWide(buf *C.WCHAR, cap C.int, s string) C.int {
	if buf == nil || cap <= 0 {
		return 0
	}
	runes := []rune(s)
	if len(runes) > int(cap)-1 {
		runes = runes[:int(cap)-1]
	}
	putWide(buf, string(runes))
	return C.int(len(runes))
}

//export cfgGetStr
func cfgGetStr(key *C.char, buf *C.WCHAR, cap C.int) C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	var v string
	switch C.GoString(key) {
	case "cache":
		v = appCfg.Cache
	case "output":
		v = appCfg.Output
	case "default_cache":
		v = filepath.Join(exeDir, "cache")
	case "default_output":
		v = filepath.Join(exeDir, "download")
	case "config_path":
		v = cfgPath
	default:
		return 0
	}
	copyWide(buf, cap, v)
	return 1
}

//export cfgSetStr
func cfgSetStr(key *C.char, value *C.WCHAR) C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	v := readWide(value)
	switch C.GoString(key) {
	case "cache":
		appCfg.Cache = v
	case "output":
		appCfg.Output = v
	default:
		return 0
	}
	return 1
}

//export cfgSave
func cfgSave() C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	data, err := json.MarshalIndent(appCfg, "", "  ")
	if err != nil {
		return 0
	}
	data = append(data, '\n')
	if err := os.WriteFile(cfgPath, data, 0666); err != nil {
		return 0
	}
	return 1
}
