@echo off
setlocal
cd /d "%~dp0"
set CGO_ENABLED=1
set GOOS=linux
set GOARCH=amd64
set CC=%~dp0cc-linux.bat
set CGO_CFLAGS=-Os -fshort-wchar -fno-sanitize=undefined
go build -tags netgo -trimpath -ldflags="-s -w -buildid=" -o GoMusic-linux . || exit /b 1
go build -tags "netgo nofont" -trimpath -ldflags="-s -w -buildid=" -o GoMusic-linux-nofont . || exit /b 1
if exist "C:\msys64\usr\bin\upx.exe" (
  "C:\msys64\usr\bin\upx.exe" --best --lzma -f GoMusic-linux >nul || exit /b 1
  "C:\msys64\usr\bin\upx.exe" --best --lzma -f GoMusic-linux-nofont >nul || exit /b 1
)
