//go:build windows

package main

import (
	"os"
	"syscall"
)

func lastAccess(info os.FileInfo) int64 {
	if data, ok := info.Sys().(*syscall.Win32FileAttributeData); ok {
		return data.LastAccessTime.Nanoseconds()
	}
	return info.ModTime().UnixNano()
}
