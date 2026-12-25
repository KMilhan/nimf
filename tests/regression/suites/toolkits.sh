#!/bin/bash
# Types Hangul into real GTK3, GTK4, Qt5 and Qt6 programs through the installed
# input modules and XIM. This finds modules that a distribution's toolkit does
# not load, for example because of a wrong directory or a private Qt ABI.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh
# shellcheck source=tests/regression/suites/kwin-session.sh
source ./kwin-session.sh

start_kwin wayland-nimfx-tk 800 600 || { fail 'KWin did not start'; exit; }
start_injector || { fail 'the injector did not start'; exit; }
# shellcheck disable=SC1091
source "$session/x11"
start_nimfx
wait_for 20 nimfx_is_ready 'nimfx_wayland_start' || { fail 'the daemon did not start'; exit; }

# check NAME PROGRAM [ENVIRONMENT...]
check() {
    local name=$1 program=$2
    shift 2
    if ! start_probe "$program" "$@"; then
        fail "$name: the window did not get the focus"
        tail -n 5 "$results/$program-stderr.log"
    else
        sleep 0.5
        inject tap $KEY_G $KEY_K $KEY_S
        # XIM clients may leave the preedit to a window of the daemon.
        if [[ $name != *XIM* ]] && ! wait_for 5 logged 'preedit 한'; then
            fail "$name: no preedit"
        fi
        inject tap $KEY_SPACE
        expect_text '한 ' "$name composes"
        cp "$probe_log" "$results/$(tr -c '[:alnum:]\n' '-' <<< "$name").log"
    fi
    kill "$probe_pid" 2>/dev/null
    wait_for 5 is_gone "$probe_pid"
}

check 'GTK4 on Wayland' nimfx-entry-probe GTK_IM_MODULE=nimfx GDK_BACKEND=wayland
check 'GTK4 on X11' nimfx-entry-probe GTK_IM_MODULE=nimfx GDK_BACKEND=x11
check 'GTK3 on Wayland' nimfx-entry-probe-gtk3 GTK_IM_MODULE=nimfx GDK_BACKEND=wayland
check 'GTK3 on X11' nimfx-entry-probe-gtk3 GTK_IM_MODULE=nimfx GDK_BACKEND=x11
check 'GTK3 through XIM' nimfx-entry-probe-gtk3 GTK_IM_MODULE=xim GDK_BACKEND=x11 XMODIFIERS=@im=nimfx
check 'Qt5 on X11' nimfx-entry-probe-qt5 QT_IM_MODULE=nimfx QT_QPA_PLATFORM=xcb
check 'Qt5 on Wayland' nimfx-entry-probe-qt5 QT_IM_MODULE=nimfx QT_QPA_PLATFORM=wayland
check 'Qt6 on X11' nimfx-entry-probe-qt6 QT_IM_MODULE=nimfx QT_QPA_PLATFORM=xcb
check 'Qt6 on Wayland' nimfx-entry-probe-qt6 QT_IM_MODULE=nimfx QT_QPA_PLATFORM=wayland

# The default shortcut selects Mozc. Each distribution has its own Mozc version.
if ! command -v mozc_emacs_helper > /dev/null; then
    echo "NOTE $suite: no Mozc case, since mozc_emacs_helper is not installed"
elif ! start_probe nimfx-entry-probe GTK_IM_MODULE=nimfx GDK_BACKEND=wayland; then
    fail 'Mozc: the window did not get the focus'
else
    sleep 0.5
    inject down $KEY_LEFTCTRL
    inject down $KEY_LEFTALT
    inject tap $KEY_J
    inject up $KEY_LEFTALT
    inject up $KEY_LEFTCTRL
    inject tap $KEY_A $KEY_I
    if ! wait_for 10 logged 'preedit あい'; then fail 'Mozc: no preedit'; fi
    inject tap $KEY_ENTER
    expect_text 'あい' 'Mozc composes after Ctrl+Alt+J'
    cp "$probe_log" "$results/mozc.log"
fi
kill "$probe_pid" 2>/dev/null

if kill -0 "$nimfx_pid" 2>/dev/null; then pass 'the daemon survives'; else fail 'the daemon died'; fi
