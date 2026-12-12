#!/bin/sh
set -eu
. scripts/paths.sh
mkdir -p build
dir=$(mktemp -d build/desk-XXXXXXXX)
clang++ -std=c++17 -O2 -static src/icon.cpp -o "$dir/icon.exe"
"$dir/icon.exe" "$dir/desk.ico"
echo "1 ICON \"$dir/desk.ico\"" > "$dir/art.rc"
windres "$dir/art.rc" -O coff -o "$dir/art.o"
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -DUNICODE -D_UNICODE -mwindows src/main.cpp "$dir/art.o" \
    -ld3d11 -ld3dcompiler -ldxgi -ld2d1 -ldwrite -luuid -lwinmm -o "$dir/CreatorsDesk.exe"
echo "$dir"
