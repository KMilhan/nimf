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

# Ubuntu 22.04 has VTE only for GTK3.
for version in 3 4; do
    if [[ $version == 3 ]]; then vte='vte-2.91'; else vte='vte-2.91-gtk4'; fi
    pkg-config --exists "$vte" || continue
    read -r -a flags <<< "$(pkg-config --cflags --libs "$vte")"
    "${CC:-cc}" -O1 -Wall -Wextra "$src/probes/terminal-probe.c" \
        -o "$out/nimfx-terminal-probe-gtk$version" "${flags[@]}"
done

# build_qt_probe VERSION QMAKE. Ubuntu 22.04 has no pkg-config files for Qt6.
build_qt_probe() {
    mkdir "$work/qt$1"
    cat > "$work/qt$1/probe.pro" <<EOF
QT += widgets
TARGET = nimfx-entry-probe-qt$1
SOURCES = $src/probes/entry-probe-qt.cpp
EOF
    (cd "$work/qt$1" && "$2" probe.pro > /dev/null && make -s)
    install -m 755 "$work/qt$1/nimfx-entry-probe-qt$1" "$out/"
}
build_qt_probe 5 "$(command -v qmake-qt5 /usr/lib/qt5/bin/qmake | head -n 1)"
build_qt_probe 6 "$(command -v qmake6 qmake-qt6 | head -n 1)"
