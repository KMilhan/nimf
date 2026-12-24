#!/bin/bash
# A real sway session: input-method-v2 with virtual-keyboard-v1.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
command -v sway >/dev/null || { echo 'SKIP sway: sway is not installed'; exit 77; }
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh
# shellcheck source=tests/regression/suites/wayland-cases.sh
source ./wayland-cases.sh

cat > "$session/config" <<EOF
output * resolution ${OUTPUT_WIDTH}x${OUTPUT_HEIGHT}
default_border none
focus_follows_mouse no
xwayland disable
EOF
export XDG_SESSION_TYPE=wayland
env WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 WLR_RENDERER=pixman \
    sway -d -c "$session/config" > "$results/sway.log" 2>&1 &
pids+=("$!")

find_socket() {
    WAYLAND_DISPLAY=$(find "$XDG_RUNTIME_DIR" -name 'wayland-*' -type s -printf '%f\n' | head -n 1)
    [[ -n $WAYLAND_DISPLAY ]]
}
if ! wait_for 15 find_socket; then
    fail 'sway did not start'
    exit
fi
export WAYLAND_DISPLAY
sway --version

start_injector || { fail 'the injector did not start'; exit; }
start_nimfx
if ! wait_for 20 nimfx_is_ready 'global: zwp_input_method_manager_v2'; then
    fail 'the daemon did not start'
    exit
fi
if ! start_probe nimfx-entry-probe GTK_IM_MODULE=wayland GDK_BACKEND=wayland; then
    fail 'the probe window did not get the focus'
    exit
fi
if wait_for 5 grep -q 'v2_keyboard_keymap' "$results/nimfx.log"; then
    pass 'uses input-method-v2'
else
    fail 'the daemon did not grab the keyboard through input-method-v2'
fi
sleep 0.5
run_wayland_cases told
