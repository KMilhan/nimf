#!/bin/bash
# The daemon without a session, and in a plain X11 session.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh

# stop_nimf NAME
stop_nimf() {
    local status=0
    kill -TERM "$nimf_pid" 2>/dev/null
    wait "$nimf_pid" || status=$?
    if ((status == 0)); then pass "$1: stops cleanly"; else fail "$1: exit status $status"; fi
    if grep -E 'CRITICAL|ERROR' "$results/nimf.log"; then
        fail "$1: the daemon logged critical messages"
    fi
    cp "$results/nimf.log" "$results/nimf-$2.log"
}

is_running() { kill -0 "$nimf_pid" 2>/dev/null; }

# A user unit or a login shell may start the daemon before any display exists.
start_nimf
sleep 2
if is_running && nimf_is_ready 'nimf_server_start'; then
    pass 'headless: keeps running and serves its socket'
    stop_nimf headless headless
else
    wait "$nimf_pid"
    fail "headless: the daemon died with status $?"
fi

command -v Xvfb > /dev/null || { fail 'Xvfb is not installed'; exit; }
start_xvfb || { fail 'Xvfb did not start'; exit; }
start_nimf
xim_is_registered() { xprop -root XIM_SERVERS 2>/dev/null | grep -q '@server=nimf'; }
if wait_for 20 xim_is_registered; then
    pass 'X11: registers its XIM server'
else
    fail "X11: no XIM server: $(xprop -root XIM_SERVERS 2>&1)"
fi
sleep 1
if is_running; then
    pass 'X11: keeps running without a tray'
    stop_nimf X11 x11
else
    wait "$nimf_pid"
    fail "X11: the daemon died with status $?"
fi
