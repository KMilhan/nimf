# shellcheck shell=bash
# Helpers shared by the suites. Each suite runs in its own D-Bus session.

suite=$(basename "$0" .sh)
results=${NIMFX_RESULTS:-/results}/$suite
mkdir -p "$results"
session=$(mktemp -d "/tmp/nimfx-$suite-XXXXXX")
export HOME=$session/home XDG_RUNTIME_DIR=$session/runtime
export XDG_CONFIG_HOME=$HOME/.config XDG_CACHE_HOME=$HOME/.cache XDG_DATA_HOME=$HOME/.local/share
mkdir -p "$XDG_CONFIG_HOME"
mkdir -m 700 "$XDG_RUNTIME_DIR"
unset DISPLAY WAYLAND_DISPLAY WAYLAND_SOCKET XDG_CURRENT_DESKTOP XDG_SESSION_DESKTOP
unset GTK_IM_MODULE QT_IM_MODULE XMODIFIERS GDK_BACKEND
# The keyfile backend needs no dconf service and is shared by all processes.
export GSETTINGS_BACKEND=keyfile
export GTK_A11Y=none NO_AT_BRIDGE=1 GSK_RENDERER=cairo LIBGL_ALWAYS_SOFTWARE=1
export LANG=C.UTF-8

failures=0
pids=()

pass() { echo "PASS $suite: $1"; }
fail() { echo "FAIL $suite: $1"; failures=$((failures + 1)); }
# A suite that cannot run at all. run-suites.sh decides whether that is allowed.
skip_suite() { echo "SKIP $suite: $1"; exit 77; }

finish() {
    local status=$? pid
    trap - EXIT
    exec 3>&- 4<&- 2>/dev/null || true
    for pid in "${pids[@]}"; do kill "$pid" 2>/dev/null || true; done
    sleep 0.3
    for pid in "${pids[@]}"; do kill -KILL "$pid" 2>/dev/null || true; done
    wait 2>/dev/null || true
    if ((failures > 0 || (status != 0 && status != 77))); then
        for log in "$results"/*.log; do
            [[ -e $log ]] || continue
            echo "--- $(basename "$log") (last lines)"
            tail -n 25 "$log" | cut -c1-240
        done
    fi
    rm -rf "$session"
    if ((status == 0 && failures > 0)); then status=1; fi
    exit "$status"
}
trap finish EXIT

# wait_for SECONDS COMMAND...
wait_for() {
    local tries=$(($1 * 20))
    shift
    for ((; tries > 0; tries--)); do
        if "$@"; then return 0; fi
        sleep 0.05
    done
    return 1
}

configure_nimfx() {
    gsettings set org.nimfx.engines default-engine nimfx-libhangul
    # Rime deploys its dictionaries on the first run, which is slow.
    gsettings set org.nimfx.engines.nimfx-rime active-engine false
}

# start_daemon [ENVIRONMENT...]: with the settings that are there
start_daemon() {
    env "$@" nimfx --debug --no-daemon > "$results/nimfx.log" 2>&1 &
    nimfx_pid=$!
    pids+=("$nimfx_pid")
}

start_nimfx() {
    configure_nimfx
    start_daemon "$@"
}

nimfx_is_ready() { [[ -S $XDG_RUNTIME_DIR/nimfx/socket ]] && grep -q "$1" "$results/nimfx.log"; }

start_xvfb() {
    Xvfb -displayfd 5 -screen 0 1024x768x24 -nolisten tcp \
        5> "$session/display" 2> "$results/xvfb.log" &
    pids+=("$!")
    wait_for 20 test -s "$session/display" || return 1
    DISPLAY=:$(cat "$session/display")
    export DISPLAY
}

# start_commands LOG COMMAND...: a program that takes its commands from inject.
start_commands() {
    local log=$1 reply
    shift
    mkfifo "$session/inject.in" "$session/inject.out"
    "$@" < "$session/inject.in" > "$session/inject.out" 2> "$log" &
    pids+=("$!")
    exec 3> "$session/inject.in" 4< "$session/inject.out"
    read -r -t 15 -u 4 reply && [[ $reply != failed ]]
}

start_injector() { start_commands "$results/inject.log" "$@" nimfx-inject; }

inject() {
    local reply
    echo "$*" >&3
    read -r -t 30 -u 4 reply && [[ $reply == ok ]]
}

# start_probe PROGRAM [ENVIRONMENT...]
start_probe() {
    local program=$1
    shift
    probe_log=$results/$program.log
    env "$@" "$program" > "$probe_log" 2> "$results/$program-stderr.log" &
    probe_pid=$!
    probe_mark=0
    pids+=("$probe_pid")
    wait_for 15 grep -qx 'focus entry' "$probe_log"
}

# The probe log grows, so tests look only at the lines after a mark.
probe_mark=0
mark() { probe_mark=$(wc -l < "$probe_log"); }
since_mark() { tail -n "+$((probe_mark + 1))" "$probe_log"; }
logged() { since_mark | grep -qxF -- "$1"; }
count_logged() { since_mark | grep -cxF -- "$1" || true; }
last_text() { grep '^text ' "$probe_log" | tail -n 1 | cut -c6-; }
text_is() { [[ $(last_text) == "$1" ]]; }

expect_text() {
    if wait_for 5 text_is "$1"; then pass "$2"; else fail "$2: expected '$1', got '$(last_text)'"; fi
}

# evdev key codes
KEY_BACKSPACE=14
KEY_TAB=15
KEY_G=34
KEY_I=23
KEY_J=36
KEY_K=37
KEY_S=31
KEY_Z=44
KEY_A=30
KEY_ENTER=28
KEY_F=33
KEY_M=50
KEY_SPACE=57
KEY_LEFTCTRL=29
KEY_LEFTSHIFT=42
KEY_LEFTALT=56
KEY_HANGUL=122

clear_entry() {
    inject down $KEY_LEFTCTRL
    inject tap $KEY_A
    inject up $KEY_LEFTCTRL
    inject tap $KEY_BACKSPACE
    wait_for 5 text_is ''
}
