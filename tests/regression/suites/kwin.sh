#!/bin/bash
# Real KWin sessions, since KWin starts its input method itself.
#
# KWin offers input-method-v1 only to the program that it starts (Virtual
# Keyboard in System Settings). A daemon from XDG autostart gets no input-method
# protocol, so clients reach it through the toolkit modules.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh
# shellcheck source=tests/regression/suites/kwin-session.sh
source ./kwin-session.sh
# shellcheck source=tests/regression/suites/wayland-cases.sh
source ./wayland-cases.sh
kwin_wayland --version

echo '-- started by KWin (input-method-v1)'
cat > "$session/input-method" <<EOF
#!/bin/bash
echo \$\$ > '$session/nimf.pid'
exec nimf --debug --no-daemon > '$results/nimf.log' 2>&1
EOF
chmod +x "$session/input-method"
configure_nimf
start_kwin wayland-nimf-v1 "$OUTPUT_WIDTH" "$OUTPUT_HEIGHT" \
    --inputmethod "$session/input-method" || { fail 'KWin did not start'; exit; }
start_injector || { fail 'the injector did not start'; exit; }
if ! wait_for 20 nimf_is_ready 'global: zwp_input_method_v1'; then
    fail 'KWin did not start the daemon, or it got no input-method-v1'
    exit
fi
nimf_pid=$(cat "$session/nimf.pid")
start_probe nimf-entry-probe GTK_IM_MODULE=wayland GDK_BACKEND=wayland ||
    { fail 'the probe window did not get the focus'; exit; }
if wait_for 5 grep -q 'input_method_keyboard_keymap' "$results/nimf.log"; then
    pass 'uses input-method-v1'
else
    fail 'the daemon did not grab the keyboard through input-method-v1'
fi
sleep 0.5
run_wayland_cases untold
stop_session

echo '-- started by the desktop session (toolkit module)'
start_kwin wayland-nimf-im "$OUTPUT_WIDTH" "$OUTPUT_HEIGHT" ||
    { fail 'KWin did not start again'; exit; }
start_injector || { fail 'the injector did not start again'; exit; }
start_nimf
wait_for 20 nimf_is_ready 'nimf_wayland_start' ||
    { fail 'the daemon does not run without an input-method protocol'; exit; }
start_probe nimf-entry-probe GTK_IM_MODULE=nimf GDK_BACKEND=wayland ||
    { fail 'the probe window did not get the focus again'; exit; }
sleep 0.5
case_composition
case_release_after_focus_change
if kill -0 "$nimf_pid" 2>/dev/null; then
    pass 'the daemon survives without an input-method protocol'
else
    fail 'the daemon died without an input-method protocol'
fi
