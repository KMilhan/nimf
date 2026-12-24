#!/bin/bash
# Moves from Fcitx5 and ibus-hangul to the installed nimfx, as INSTALL.md says.
#
# Suites have no root and no network, so the image build does the steps that need
# the old packages. Failures do not stop the build, because the other suites can
# still run. The migration suite checks the result.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/guide.sh
source ./guide.sh
source /etc/os-release

case "$ID" in
debian|ubuntu) label='Ubuntu, Debian' ;;
fedora) label=Fedora ;;
opensuse*) label=openSUSE ;;
arch) label=Arch ;;
esac

out=/migration
install -d -o tester -g "$(id -gn tester)" "$out"
exec > "$out/migrate.log" 2>&1

for package in fcitx5 fcitx5-hangul fcitx5-mozc ibus-hangul ibus nimfx; do
    if is_installed "$package"; then echo "$package"; fi
done > "$out/installed-before"

# as_user HOME COMMANDS
as_user() {
    echo "== $1: $2"
    runuser -u tester -- env HOME="$out/$1" XDG_CONFIG_HOME="$out/$1/.config" \
        GSETTINGS_BACKEND=keyfile dbus-run-session bash -c "$2"
    echo "== status $?"
}
# "39" is Sebeolsik 390. The files stand for the user's own Rime settings.
as_user from-ibus 'mkdir -p ~/.config/ibus/rime && echo ibus > ~/.config/ibus/rime/default.custom.yaml
    gsettings set org.freedesktop.ibus.engine.hangul hangul-keyboard 39'
as_user from-fcitx5 'mkdir -p ~/.local/share/fcitx5/rime &&
    echo fcitx5 > ~/.local/share/fcitx5/rime/default.custom.yaml'
case "$ID" in
debian|ubuntu)
    as_user from-ibus 'im-config -n ibus'
    as_user from-fcitx5 'im-config -n fcitx5'
    ;;
esac
# Nimfx may have created its Rime directory already.
as_user from-ibus 'mkdir -p ~/.config/nimfx/rime'
as_user from-ibus "$(guide_commands 'org.freedesktop.ibus.engine.hangul')"
as_user from-ibus "$(guide_commands '.config/ibus/rime')"
as_user from-fcitx5 "$(guide_commands '.local/share/fcitx5/rime')"

# Often only ibus-hangul brought in ibus. A command that also removes unused
# dependencies would then break the input of GNOME.
case "$ID" in
debian|ubuntu) apt-mark auto ibus ;;
fedora) dnf mark -y dependency ibus ;;
arch) pacman -D --asdeps ibus ;;
esac

# as_root COMMANDS: answers every question with yes. Some images lack sudo, and
# zypper takes answers only from a terminal.
as_root() {
    echo "== root: $1"
    bash -c 'sudo() { "$@"; }
        zypper() { command zypper --non-interactive "$@"; }
        '"$1" < <(yes)
    echo "== status $?"
}
as_root "$(guide_commands "'fcitx5*'" "$label")"
as_root "$(guide_commands 'ibus-hangul' "$label")"
