#!/bin/bash
# Usage: build.sh SOURCE_DIR OUTPUT_DIR
set -euo pipefail
src=$1/tests/regression
out=$2
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

mkdir -p "$out"
sources=()
for xml in "$src/protocols/fake-input.xml" \
           "$src/protocols/wlr-virtual-pointer-unstable-v1.xml" \
           "$1/modules/services/wayland/protocols/virtual-keyboard-unstable-v1.xml"; do
    name=$(basename "$xml" .xml)
    wayland-scanner client-header "$xml" "$work/$name-client-protocol.h"
    wayland-scanner private-code "$xml" "$work/$name-protocol.c"
    sources+=("$work/$name-protocol.c")
done

read -r -a flags <<< "$(pkg-config --cflags --libs wayland-client xkbcommon)"
"${CC:-cc}" -O1 -Wall -Wextra -I"$work" "$src/probes/inject.c" "${sources[@]}" \
    -o "$out/nimfx-inject" "${flags[@]}"
read -r -a flags <<< "$(pkg-config --cflags --libs ibus-1.0)"
"${CC:-cc}" -O1 -Wall -Wextra "$src/probes/ibus-probe.c" \
    -o "$out/nimfx-ibus-probe" "${flags[@]}"
read -r -a flags <<< "$(pkg-config --cflags --libs gtk4)"
"${CC:-cc}" -O1 -Wall -Wextra "$src/probes/entry-probe.c" \
    -o "$out/nimfx-entry-probe" "${flags[@]}"
read -r -a flags <<< "$(pkg-config --cflags --libs gtk+-3.0)"
"${CC:-cc}" -O1 -Wall -Wextra "$src/probes/entry-probe-gtk3.c" \
    -o "$out/nimfx-entry-probe-gtk3" "${flags[@]}"

# Ubuntu 22.04 has no pkg-config files for Qt6.
qmake=$(command -v qmake6 || command -v qmake-qt6)
cat > "$work/probe.pro" <<EOF
QT += widgets
TARGET = nimfx-entry-probe-qt6
SOURCES = $src/probes/entry-probe-qt6.cpp
EOF
(cd "$work" && "$qmake" probe.pro > /dev/null && make -s)
install -m 755 "$work/nimfx-entry-probe-qt6" "$out/"
