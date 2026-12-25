#!/bin/bash
set -euo pipefail
ulimit -c 0
cd /src

mkdir -p m4
gtkdocize
autoreconf --force --install
profile_option=--disable-profiling
if [[ ${NIMFX_BUILD_PROFILING:-0} == 1 ]]; then profile_option=--enable-profiling; fi
./configure --prefix=/usr --enable-gtk4 "$profile_option"
make -j8
if ! make check; then
    cat libnimfx/test-suite.log modules/*/*/test-suite.log 2>/dev/null || true
    exit 1
fi
if [[ ${NIMFX_BUILD_PROFILING:-0} == 1 ]]; then
    bash tests/profile/check.sh
fi
make install
ldconfig
glib-compile-schemas /usr/share/glib-2.0/schemas
# GTK's cache tool loads the instrumented module without an instrumented main.
ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=0 make update-gtk-im-cache

read -r -a cflags <<< "${CFLAGS:-}"
read -r -a cxxflags <<< "${CXXFLAGS:-}"
read -r -a ldflags <<< "${LDFLAGS:-}"
read -r -a flags <<< "$(pkg-config --cflags --libs gio-unix-2.0)"
"${CC:-cc}" "${cflags[@]}" -Wall -Wextra -Ilibnimfx -Imodules/engines/nimfx-mozc tests/mozc/helper-probe.c \
    modules/engines/nimfx-mozc/nimfx-mozc-helper.c \
    modules/engines/nimfx-mozc/nimfx-mozc-sexp.c \
    -o /usr/local/bin/nimfx-helper-probe "${flags[@]}" "${ldflags[@]}"

for version in 3 4; do
    package=gtk+-3.0
    if [[ $version == 4 ]]; then package=gtk4; fi
    read -r -a flags <<< "$(pkg-config --cflags --libs "$package")"
    "${CC:-cc}" "${cflags[@]}" -Wall -Wextra tests/mozc/gtk-probe.c -o /usr/local/bin/nimfx-gtk$version-probe "${flags[@]}" "${ldflags[@]}"
done
for version in 5 6; do
    read -r -a flags <<< "$(pkg-config --cflags --libs "Qt${version}Widgets")"
    "${CXX:-c++}" "${cxxflags[@]}" -Wall -Wextra -fPIC tests/mozc/qt-probe.cpp -o "/usr/local/bin/nimfx-qt$version-probe" "${flags[@]}" "${ldflags[@]}"
done
if ! id tester >/dev/null 2>&1; then useradd --create-home tester; fi
install -d -o tester -g tester /results
