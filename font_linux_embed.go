//go:build linux && !nofont

package main

import _ "embed"

//go:embed assets/font.ttf
var fontData []byte
