@echo off
setlocal
cd /d "%~dp0"
set CGO_ENABLED=1
windres icons.rc -o icons_windows_amd64.syso || exit /b 1
go build -trimpath -ldflags="-H=windowsgui -s -w -buildid= -extldflags=-s" -o GoMusic.exe . || exit /b 1
if exist "C:\msys64\usr\bin\upx.exe" (
  "C:\msys64\usr\bin\upx.exe" --best --lzma -f GoMusic.exe >nul || exit /b 1
)
