#!/bin/bash
# Adds what the suites need to a build image from .docker.
set -euo pipefail
source /etc/os-release
# migrate.sh moves from these to nimfx and removes them.
old_input_methods=(fcitx5 fcitx5-hangul fcitx5-mozc ibus-hangul)

case "$ID" in
debian|ubuntu)
    export DEBIAN_FRONTEND=noninteractive
    apt-get -qq update
    apt-get install -y --no-install-recommends \
        kwin-wayland sway xwayland xvfb x11-utils x11-xkb-utils dbus libcap2-bin locales \
        ibus libglib2.0-bin libwayland-dev libwayland-bin qtwayland5 qt6-wayland qt6-qpa-plugins \
        rime-data-luna-pinyin binutils im-config dconf-cli systemd libvte-2.91-dev \
        "${old_input_methods[@]}"
    # Ubuntu 22.04 has VTE only for GTK3.
    if [[ ${VERSION_ID:-} != 22.04 ]]; then
        apt-get install -y --no-install-recommends libvte-2.91-gtk4-dev
    fi
    # Ubuntu 22.04 has the headless backend of KWin in a separate package.
    if [[ ${VERSION_ID:-} == 22.04 ]]; then
        apt-get install -y --no-install-recommends kwin-wayland-backend-virtual
    fi
    # The tool that writes the settings of Plasma, which a KDE desktop has.
    if [[ $(dpkg-query -W -f '${Version}' kwin-wayland) == 4:5.* ]]; then
        apt-get install -y --no-install-recommends libkf5config-bin
    else
        apt-get install -y --no-install-recommends libkf6config-bin
    fi
    localedef -i ko_KR -f UTF-8 ko_KR.UTF-8
    ;;
fedora)
    # Files instead of package names, since the names change more often.
    dnf install -y sway /usr/bin/kwin_wayland /usr/bin/Xwayland /usr/bin/Xvfb \
        /usr/bin/xprop /usr/bin/xkbcomp /usr/bin/ibus-daemon /usr/bin/dbus-run-session /usr/bin/gsettings \
        /usr/bin/wayland-scanner libcap glibc-langpack-ko qt5-qtwayland qt6-qtwayland \
        gtk3-immodule-xim \
        binutils findutils shadow-utils dconf /usr/bin/kwriteconfig6 \
        'pkgconfig(vte-2.91)' 'pkgconfig(vte-2.91-gtk4)' \
        "${old_input_methods[@]}" fcitx5-autostart
    ;;
opensuse*)
    # Package names, since zypper does not find every file in the repositories.
    zypper --non-interactive install --no-recommends \
        xinit \
        kwin6 xwayland xorg-x11-server-Xvfb xprop xkbcomp ibus dbus-1-daemon glib2-tools \
        wayland-devel libcap-progs glibc-locale libqt5-qtwayland qt6-wayland gtk3-immodule-xim \
        binutils findutils shadow dconf gsettings-backend-dconf systemd \
        'pkgconfig(vte-2.91)' 'pkgconfig(vte-2.91-gtk4)' \
        "${old_input_methods[@]}"
    # Leap may lack sway. run-suites.sh then reports that suite as skipped.
    zypper --non-interactive install --no-recommends sway || true
    ;;
arch)
    pacman -Syu --noconfirm --needed \
        sway kwin xorg-xwayland xorg-server-xvfb xorg-xprop xorg-xkbcomp \
        dbus ibus libcap qt5-wayland qt6-wayland rime-luna-pinyin binutils dconf kconfig \
        vte3 vte4 \
        "${old_input_methods[@]}"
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
