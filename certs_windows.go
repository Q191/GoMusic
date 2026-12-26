//go:build windows

package main

import _ "embed"

//go:embed assets/cacert.pem
var embeddedCABytes []byte

func embeddedRoots() []byte { return embeddedCABytes }
