#!/bin/bash
# What the installed distribution package contains and enables.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh

if command -v dpkg > /dev/null && dpkg -s nimf > /dev/null 2>&1; then
    format=deb
    files=$(dpkg -L nimf)
elif command -v rpm > /dev/null && rpm -q nimf > /dev/null 2>&1; then
    format=rpm
    files=$(rpm -ql nimf nimf-devel)
elif command -v pacman > /dev/null; then
    format=arch
    files=$(pacman -Qlq nimf)
else
    fail 'the nimf package is not installed'
    exit
fi
echo "$files" > "$results/files.txt"

# find_file REGEX, for the end of a path
find_file() { grep -E "$1\$" <<< "$files" | head -n 1; }

missing=()
for pattern in \
    /bin/nimf /bin/nimf-settings /bin/nimf-settings-wrapper \
    '/libnimf\.so\.1' /nimf/nimf.h /pkgconfig/nimf.pc \
    /immodules/im-nimf-gtk3.so /immodules/libim-nimf-gtk4.so \
    /platforminputcontexts/libqt6im-nimf.so \
    /nimf-ibus /ibus/component/nimf.xml \
    /modules/libnimf-{system-keyboard,libhangul,rime,mozc}.so \
    /services/libnimf-{candidate,indicator,nim,preedit-window,wayland,xim}.so \
    /org.nimf.gschema.xml /applications/nimf-settings.desktop \
    /xdg/autostart/nimf-settings-autostart.desktop; do
    [[ -n $(find_file "$pattern") ]] || missing+=("$pattern")
done
if ((${#missing[@]} == 0)); then
    pass "the $format package has every module and client"
else
    fail "missing from the $format package: ${missing[*]}"
fi

broken=$(while read -r file; do
    [[ -f $file && ($file == *.so* || $file == */bin/* || $file == */nimf-ibus) ]] || continue
    ldd "$file" 2>/dev/null | grep 'not found' | sed "s|^|$file:|"
    readelf -d "$file" 2>/dev/null | grep -E 'R(UN)?PATH' |
        grep -vE '\[/usr/lib(64)?\]' | sed "s|^|$file:|"
done <<< "$files")
if [[ -z $broken ]]; then
    pass 'all libraries resolve, without a foreign run path'
else
    fail "bad linkage: $broken"
fi

# The daemon belongs to the user session. It must never run as root.
if grep -E '/systemd/system/' <<< "$files" ||
   find /etc/systemd/system /usr/lib/systemd/system /lib/systemd/system \
       -name 'nimf*' 2>/dev/null | grep .; then
    fail 'installs a system unit'
else
    pass 'installs no system unit'
fi
# XDG autostart runs the daemon, so an enabled user unit would start a second.
if find /etc/systemd/user /usr/lib/systemd/user -name 'nimf*' -path '*.wants/*' \
       2>/dev/null | grep .; then
    fail 'enables the user unit'
else
    pass 'leaves the user unit disabled'
fi

component=$(find_file /ibus/component/nimf.xml)
bridge=$(sed -n 's|.*<exec>\(.*\)</exec>.*|\1|p' "${component:-/dev/null}")
if [[ -x $bridge ]]; then
    pass "IBus finds $bridge"
else
    fail "the IBus component starts '$bridge', which does not exist"
fi

if [[ $(gsettings get org.nimf.engines default-engine 2>&1) == *nimf-* ]]; then
    pass 'the settings schemas are compiled'
else
    fail 'the settings schemas are not compiled'
fi

# Mozc is the Japanese engine, so it must work without further setup. Arch has
# the helper only in the AUR.
if [[ $(gsettings get org.nimf.engines.nimf-mozc active-engine 2>&1) != true ]]; then
    fail 'Mozc is not enabled by default'
elif [[ $format != arch ]] && ! command -v mozc_emacs_helper > /dev/null; then
    fail "the $format package does not install mozc_emacs_helper"
else
    pass 'Mozc is enabled by default'
fi

qt_plugins=$( (qmake6 -query QT_INSTALL_PLUGINS || qmake-qt6 -query QT_INSTALL_PLUGINS) 2>/dev/null)
if [[ -e $qt_plugins/platforminputcontexts/libqt6im-nimf.so ]]; then
    pass "the Qt6 plugin is in $qt_plugins"
else
    fail "Qt6 looks for plugins in '$qt_plugins'"
fi
