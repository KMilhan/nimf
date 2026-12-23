#!/bin/bash
# Adds what the suites need to a build image from .docker.
set -euo pipefail
source /etc/os-release

case "$ID" in
debian|ubuntu)
    export DEBIAN_FRONTEND=noninteractive
    apt-get -qq update
    apt-get install -y --no-install-recommends \
        kwin-wayland sway xwayland xvfb x11-utils x11-xkb-utils dbus libcap2-bin locales \
        libglib2.0-bin libwayland-dev libwayland-bin qt6-wayland qt6-qpa-plugins \
        rime-data-luna-pinyin binutils
    # Ubuntu 22.04 has the headless backend of KWin in a separate package.
    if apt-cache policy kwin-wayland-backend-virtual | grep -q 'Candidate: [0-9]'; then
        apt-get install -y --no-install-recommends kwin-wayland-backend-virtual
    fi
    localedef -i ko_KR -f UTF-8 ko_KR.UTF-8
    ;;
fedora)
    # Files instead of package names, since the names change more often.
    dnf install -y sway /usr/bin/kwin_wayland /usr/bin/Xwayland /usr/bin/Xvfb \
        /usr/bin/xprop /usr/bin/xkbcomp /usr/bin/dbus-run-session /usr/bin/gsettings \
        /usr/bin/wayland-scanner libcap glibc-langpack-ko qt6-qtwayland \
        gtk3-immodule-xim \
        binutils findutils shadow-utils
    ;;
opensuse*)
    # Package names, since zypper does not find every file in the repositories.
    zypper --non-interactive install --no-recommends \
        kwin6 xwayland xorg-x11-server-Xvfb xprop xkbcomp dbus-1-daemon glib2-tools \
        wayland-devel libcap-progs glibc-locale qt6-wayland gtk3-immodule-xim \
        binutils findutils shadow
    # Leap may lack sway. run-suites.sh then reports that suite as skipped.
    zypper --non-interactive install --no-recommends sway || true
    ;;
arch)
    pacman -Syu --noconfirm --needed \
        sway kwin xorg-xwayland xorg-server-xvfb xorg-xprop xorg-xkbcomp \
        dbus libcap qt6-wayland rime-luna-pinyin binutils
    ;;
*)
    echo "Unsupported distribution: $ID" >&2
    exit 1
    ;;
esac

# An unprivileged container cannot execute a program with file capabilities.
for compositor in kwin_wayland sway; do
    setcap -r "$(command -v "$compositor")" 2>/dev/null || true
done
# X servers of an ordinary user cannot create this directory safely.
install -d -m 1777 /tmp/.X11-unix
id tester > /dev/null 2>&1 || useradd --create-home tester
install -d -o tester -g "$(id -gn tester)" /results
