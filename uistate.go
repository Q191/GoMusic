package main

/*
#include "platform.h"
*/
import "C"

//export colGet
func colGet(i C.int) C.int {
	idx := int(i)
	cfgMu.Lock()
	defer cfgMu.Unlock()
	if idx < 0 || idx >= len(appCfg.Cols) {
		return 0
	}
	return C.int(appCfg.Cols[idx])
}

//export colSet
func colSet(i, v C.int) {
	idx := int(i)
	if idx < 0 || idx > 8 {
		return
	}
	cfgMu.Lock()
	if len(appCfg.Cols) != 9 {
		appCfg.Cols = make([]int, 9)
	}
	appCfg.Cols[idx] = int(v)
	cfgMu.Unlock()
}

//export dlAddHistory
func dlAddHistory(title, state *C.WCHAR, progress C.int) {
	e := dlHistoryEntry{Title: readWide(title), State: readWide(state), Progress: int(progress)}
	cfgMu.Lock()
	appCfg.DlHistory = append(appCfg.DlHistory, e)
	if len(appCfg.DlHistory) > 100 {
		appCfg.DlHistory = appCfg.DlHistory[len(appCfg.DlHistory)-100:]
	}
	cfgMu.Unlock()
	cfgSave()
}

//export dlHistoryCount
func dlHistoryCount() C.int {
	cfgMu.Lock()
	defer cfgMu.Unlock()
	return C.int(len(appCfg.DlHistory))
}

//export dlHistoryAt
func dlHistoryAt(i C.int, title, state *C.WCHAR, progress *C.int) C.int {
	idx := int(i)
	cfgMu.Lock()
	if idx < 0 || idx >= len(appCfg.DlHistory) {
		cfgMu.Unlock()
		return 0
	}
	e := appCfg.DlHistory[idx]
	cfgMu.Unlock()
	putWide(title, e.Title)
	putWide(state, e.State)
	if progress != nil {
		*progress = C.int(e.Progress)
	}
	return 1
}
