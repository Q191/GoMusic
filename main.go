//go:build windows

package main

/*
#cgo windows LDFLAGS: -lcomctl32 -lgdi32 -lshell32 -lole32 -luuid -lwinmm -lmsimg32
int desktop(void);
*/
import "C"
import "os"

func main() { os.Exit(int(C.desktop())) }
