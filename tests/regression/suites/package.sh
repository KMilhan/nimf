#!/bin/bash
# What the installed distribution package contains and enables.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh

if command -v dpkg > /dev/null && dpkg -s nimfx > /dev/null 2>&1; then
    format=deb
    files=$(dpkg -L nimfx)
elif command -v rpm > /dev/null && rpm -q nimfx > /dev/null 2>&1; then
    format=rpm
    files=$(rpm -ql nimfx nimfx-devel)
elif command -v pacman > /dev/null; then
    format=arch
    files=$(pacman -Qlq nimfx)
else
    fail 'the nimfx package is not installed'
    exit
fi
echo "$files" > "$results/files.txt"

# find_file REGEX, for the end of a path
find_file() { grep -E "$1\$" <<< "$files" | head -n 1; }

missing=()
for pattern in \
    /bin/nimfx /bin/nimfx-settings /bin/nimfx-settings-wrapper \
    '/libnimfx\.so\.1' /nimfx/nimfx.h /pkgconfig/nimfx.pc \
    /immodules/im-nimfx-gtk3.so /immodules/libim-nimfx-gtk4.so \
    /platforminputcontexts/libqt{5,6}im-nimfx.so \
    /nimfx-ibus /ibus/component/nimfx.xml \
    /modules/libnimfx-{system-keyboard,libhangul,rime,mozc}.so \
    /services/libnimfx-{candidate,indicator,nim,preedit-window,wayland,xim}.so \
    /org.nimfx.gschema.xml /applications/nimfx-settings.desktop \
    /xdg/autostart/nimfx-settings-autostart.desktop; do
    [[ -n $(find_file "$pattern") ]] || missing+=("$pattern")
done
if ((${#missing[@]} == 0)); then
    pass "the $format package has every module and client"
else
    fail "missing from the $format package: ${missing[*]}"
fi

# build-package.sh installed packages with the old name before this one.
case $format in
deb) old=$(dpkg-query -W -f '${db:Status-Abbrev}${Package}\n' '*nimf' 'nimf-*' 2>/dev/null | grep '^ii') ;;
rpm) old=$(rpm -qa 'nimf' 'nimf-*') ;;
arch) old=$(pacman -Qq nimf 2>/dev/null) ;;
esac
if [[ -z $old ]]; then
    pass 'replaces the nimf packages'
else
    fail "leaves nimf packages installed: $old"
fi

broken=$(while read -r file; do
    [[ -f $file && ($file == *.so* || $file == */bin/* || $file == */nimfx-ibus) ]] || continue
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
       -name 'nimfx*' 2>/dev/null | grep .; then
    fail 'installs a system unit'
else
    pass 'installs no system unit'
fi
# XDG autostart runs the daemon, so an enabled user unit would start a second.
if find /etc/systemd/user /usr/lib/systemd/user -name 'nimfx*' -path '*.wants/*' \
       2>/dev/null | grep .; then
    fail 'enables the user unit'
else
    pass 'leaves the user unit disabled'
fi

component=$(find_file /ibus/component/nimfx.xml)
bridge=$(sed -n 's|.*<exec>\(.*\)</exec>.*|\1|p' "${component:-/dev/null}")
if [[ -x $bridge ]]; then
    pass "IBus finds $bridge"
else
    fail "the IBus component starts '$bridge', which does not exist"
fi

if [[ $(gsettings get org.nimfx.engines default-engine 2>&1) == *nimfx-* ]]; then
    pass 'the settings schemas are compiled'
else
    fail 'the settings schemas are not compiled'
fi

# Mozc is the Japanese engine, so it must work without further setup. Arch has
# the helper only in the AUR.
if [[ $(gsettings get org.nimfx.engines.nimfx-mozc active-engine 2>&1) != true ]]; then
    fail 'Mozc is not enabled by default'
elif [[ $format != arch ]] && ! command -v mozc_emacs_helper > /dev/null; then
    fail "the $format package does not install mozc_emacs_helper"
else
    pass 'Mozc is enabled by default'
fi

# check_qt_plugin VERSION QMAKE
check_qt_plugin() {
    local plugins
    plugins=$("$2" -query QT_INSTALL_PLUGINS)
    if [[ -e $plugins/platforminputcontexts/libqt$1im-nimfx.so ]]; then
        pass "the Qt$1 plugin is in $plugins"
    else
        fail "Qt$1 looks for plugins in '$plugins'"
    fi
}
check_qt_plugin 5 "$(command -v qmake-qt5 /usr/lib/qt5/bin/qmake | head -n 1)"
check_qt_plugin 6 "$(command -v qmake6 qmake-qt6 | head -n 1)"

# Most desktops no longer need Qt5, so the package must not install it.
case $format in
deb) requires=$(dpkg-query -W -f '${Depends}' nimfx) ;;
rpm) requires=$(rpm -q --requires nimfx) ;;
arch) requires=$(pacman -Qi nimfx | sed -n '/^Depends On/p') ;;
esac
if [[ -z $requires ]]; then
    fail 'cannot read the dependencies of the package'
elif grep -iE 'qt5|qtbase5' <<< "$requires"; then
    fail 'the package depends on Qt5'
else
    pass 'the package does not depend on Qt5'
fi
