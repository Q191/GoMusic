//go:build linux

package main

/*
#cgo linux LDFLAGS: -ldl -lm
#include <stdlib.h>
int linuxDesktop(const void *font, int fontLen,
                 const void *icons, int iconsLen,
                 const void *disc, int discLen,
                 const void *play, int playLen,
                 const void *pause, int pauseLen);
*/
import "C"
import (
	_ "embed"
	"os"
	"unsafe"
)

//go:embed icons.bmp
var iconsData []byte

//go:embed disc.bmp
var discData []byte

//go:embed play.bmp
var playData []byte

//go:embed pause.bmp
var pauseData []byte

func main() {
	var fontPtr unsafe.Pointer
	fontLen := 0
	if len(fontData) > 0 {
		fontPtr = unsafe.Pointer(&fontData[0])
		fontLen = len(fontData)
	}
	os.Exit(int(C.linuxDesktop(
		fontPtr, C.int(fontLen),
		unsafe.Pointer(&iconsData[0]), C.int(len(iconsData)),
		unsafe.Pointer(&discData[0]), C.int(len(discData)),
		unsafe.Pointer(&playData[0]), C.int(len(playData)),
		unsafe.Pointer(&pauseData[0]), C.int(len(pauseData)),
	)))
}
