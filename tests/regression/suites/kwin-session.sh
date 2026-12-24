# shellcheck shell=bash
# Starts headless KWin sessions. Used after lib.sh.

if ! command -v kwin_wayland > /dev/null; then skip_suite 'kwin_wayland is not installed'; fi
export XDG_SESSION_TYPE=wayland XDG_CURRENT_DESKTOP=KDE

# KWin offers fake input only to programs whose desktop file asks for it.
mkdir -p "$XDG_DATA_HOME/applications"
cat > "$XDG_DATA_HOME/applications/nimfx-inject.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=nimfx-inject
Exec=$(command -v nimfx-inject)
NoDisplay=true
X-KDE-Wayland-Interfaces=org_kde_kwin_fake_input
EOF
# KDE finds desktop files only through a menu, which a minimal system may lack.
mkdir -p "$XDG_CONFIG_HOME/menus"
cat > "$XDG_CONFIG_HOME/menus/applications.menu" <<EOF
<!DOCTYPE Menu PUBLIC "-//freedesktop//DTD Menu 1.0//EN"
 "http://www.freedesktop.org/standards/menu-spec/1.0/menu.dtd">
<Menu>
  <Name>Applications</Name>
  <DefaultAppDirs/>
  <Include><All/></Include>
</Menu>
EOF

# KWin tells only its own children where Xwayland is.
cat > "$session/save-environment" <<EOF
#!/bin/bash
echo "export DISPLAY='\$DISPLAY' XAUTHORITY='\$XAUTHORITY'" > '$session/x11.part'
mv '$session/x11.part' '$session/x11'
EOF
chmod +x "$session/save-environment"

# start_kwin SOCKET WIDTH HEIGHT [OPTION...]
start_kwin() {
    local socket=$1 width=$2 height=$3
    shift 3
    rm -f "$session/x11"
    # Q selects the renderer that needs no graphics device.
    KWIN_COMPOSE=Q kwin_wayland --virtual --xwayland --no-lockscreen --no-global-shortcuts \
        --width "$width" --height "$height" --socket "$socket" "$@" \
        "$session/save-environment" > "$results/$socket.log" 2>&1 &
    kwin_pid=$!
    pids+=("$kwin_pid")
    wait_for 20 test -S "$XDG_RUNTIME_DIR/$socket" || return 1
    wait_for 20 test -e "$session/x11" || return 1
    export WAYLAND_DISPLAY=$socket
}

stop_session() {
    local i pid
    exec 3>&- 4<&-
    for ((i = ${#pids[@]} - 1; i >= 0; i--)); do
        pid=${pids[i]}
        kill "$pid" 2>/dev/null || true
        wait_for 5 is_gone "$pid" || kill -KILL "$pid" 2>/dev/null || true
    done
    pids=()
    rm -f "$session"/inject.*
    unset WAYLAND_DISPLAY
}
is_gone() { ! kill -0 "$1" 2>/dev/null; }
