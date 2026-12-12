#!/bin/sh
set -eu
mkdir -p tools
cd tools
fetch() {
    dir=$1
    if [ ! -f "$dir.zip" ]; then
        curl -fsSL --connect-timeout 20 "$2/$dir.zip" -o "$dir.zip"
    fi
    echo "$3  $dir.zip" | sha256sum -c -
    if [ ! -d "$dir" ]; then
        /c/Windows/System32/tar.exe -xf "$dir.zip"
    fi
}
fetch llvm-mingw-20261202-ucrt-x86_64 https://github.com/mstorsjo/llvm-mingw/releases/download/20261202 89853ceeae5863c9e69b13576d0da910b586aff5b250a3a4c2951cd71b497158
fetch ffmpeg-9.1-essentials_build https://github.com/GyanD/codexffmpeg/releases/download/9.1 b9bbbb3acece000cbeec994f856649354e52c773807841e78908374b24d658fd
