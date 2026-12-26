//go:build linux

package main

import (
	"os"
	"syscall"
)

func lastAccess(info os.FileInfo) int64 {
	if st, ok := info.Sys().(*syscall.Stat_t); ok {
		return st.Atim.Sec*1e9 + st.Atim.Nsec
	}
	return info.ModTime().UnixNano()
}
