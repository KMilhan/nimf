#!/bin/bash
# Moving from Fcitx5, IBus and Nimf as INSTALL.md describes it. migrate.sh did
# the steps that need the old packages. Here the user sets up the desktop, looks
# for old settings, logs in again and types.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh
# shellcheck source=tests/regression/suites/kwin-session.sh
source ./kwin-session.sh
# shellcheck source=tests/regression/guide.sh
source ../guide.sh
source /etc/os-release
kwin_home=$HOME
cp /migration/migrate.log "$results/"

# follow TEXT: runs the code block of INSTALL.md that contains TEXT.
follow() {
    local commands
    commands=$(guide_commands "$1") || { fail "INSTALL.md has no single block with '$1'"; return 1; }
    bash -c "$commands"
}

# use_home NAME: goes on with the home directory that migrate.sh prepared.
use_home() {
    export HOME=$session/$1
    export XDG_CONFIG_HOME=$HOME/.config XDG_CACHE_HOME=$HOME/.cache XDG_DATA_HOME=$HOME/.local/share
    mkdir -p "$XDG_CONFIG_HOME"
    # kwin-session.sh wrote files for KWin to the first home.
    cp -r "$kwin_home/." "$HOME/"
    if [[ -d /migration/$1 ]]; then cp -r "/migration/$1/." "$HOME/"; fi
    # Services that D-Bus starts, such as dconf, must use these directories too.
    dbus-update-activation-environment HOME XDG_CONFIG_HOME XDG_CACHE_HOME XDG_DATA_HOME \
        XDG_RUNTIME_DIR
}

# leave_old_settings NAME: what users add by hand to select an input method.
leave_old_settings() {
    mkdir -p "$XDG_CONFIG_HOME"/{environment.d,autostart}
    printf '%s\n' "GTK_IM_MODULE=$1" "QT_IM_MODULE=$1" "XMODIFIERS=@im=$1" \
        > "$XDG_CONFIG_HOME/environment.d/$1.conf"
    sed 's/^/export /' "$XDG_CONFIG_HOME/environment.d/$1.conf" | tee "$HOME/.profile" > "$HOME/.xprofile"
    printf '%s\n' '[Desktop Entry]' Type=Application "Name=$1" "Exec=$1" \
        > "$XDG_CONFIG_HOME/autostart/$1.desktop"
}

setting() { gsettings get org.nimfx setup-environment-variables; }
setting_is() { [[ $(setting) == "$1" ]]; }

# Turns on "Setup environment variables" in the settings program. If it is on
# already, turns it off first. The program reacts in the same way when gsettings
# changes the setting and when the user clicks the switch.
turn_on_variables() {
    local link=$XDG_CONFIG_HOME/environment.d/50-input.conf shown=false opposite=true
    # The program starts with a switch that shows whether the variables are set.
    # Change the setting before, to see when the program has corrected it.
    if [[ -e $link ]] && grep -q environment-d-generator "$HOME/.xprofile"; then
        shown=true opposite=false
    fi
    gsettings set org.nimfx setup-environment-variables "$opposite"
    nimfx-settings > "$results/settings.log" 2>&1 &
    pids+=("$!")
    if wait_for 20 setting_is "$shown"; then
        if [[ $shown == true ]]; then
            gsettings set org.nimfx setup-environment-variables false
            wait_for 5 test ! -L "$link" || fail 'the settings program keeps the old variables'
        fi
        gsettings set org.nimfx setup-environment-variables true
        wait_for 5 test -e "$link" || fail 'the settings program does not set the variables'
        # It writes .xprofile after the link.
        wait_for 5 grep -q environment-d-generator "$HOME/.xprofile" ||
            fail 'the settings program does not write .xprofile'
    else
        fail 'the settings program does not start'
    fi
    kill "${pids[-1]}" 2> /dev/null
    wait_for 5 is_gone "${pids[-1]}"
}

# Step 2 of the guide for this distribution
set_up_desktop() {
    case $ID in
    debian|ubuntu)
        im-config -n nimfx >> "$results/im-config.log" 2>&1
        # Nimf had the same switch. Its file stays in /etc until "apt purge nimf".
        if [[ $VERSION_ID == 26.04 || -L $XDG_CONFIG_HOME/environment.d/50-input.conf ]]; then
            turn_on_variables
        fi
        ;;
    *)
        turn_on_variables
        case $ID in
        fedora) follow '.config/imsettings' ;;
        opensuse*) follow '>> ~/.profile' ;;
        esac
        (cd ../../.. && follow 'cp debian/nimfx-autostart.desktop')
        ;;
    esac
}

# login_variables SESSION_TYPE: what a program sees after a login. In a Wayland
# session, systemd reads environment.d before the login shell runs. In an X11
# session, most display managers read .xprofile after it. LightDM on openSUSE
# does not. The scripts that Debian and Fedora run for X11 come last. The script
# on Fedora changes a setting. In the default backend, that would start a dconf
# service that keeps the home directory of this case for the next one.
login_variables() {
    # shellcheck disable=SC2016
    env -i HOME="$HOME" USER=tester SHELL=/bin/bash PATH=/usr/bin:/bin LANG=C.UTF-8 \
        DBUS_SESSION_BUS_ADDRESS="$DBUS_SESSION_BUS_ADDRESS" \
        GSETTINGS_BACKEND="$GSETTINGS_BACKEND" DISTRIBUTION="$ID" \
        XDG_SESSION_TYPE="$1" XDG_CURRENT_DESKTOP=KDE bash -c '
            set -a
            if [ -r /etc/environment ]; then . /etc/environment; fi
            if [ "$XDG_SESSION_TYPE" = wayland ]; then
                eval "$(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)"
            fi
            exec bash -l -c '\''
                if [ "$XDG_SESSION_TYPE" = x11 ]; then
                    case $DISTRIBUTION in
                    opensuse*) ;;
                    *) . "$HOME/.xprofile" ;;
                    esac
                    for script in /etc/X11/Xsession.d/70im-config_launch \
                            /etc/X11/xinit/xinitrc.d/50-xinput.sh; do
                        if [ -r "$script" ]; then . "$script" >&2; fi
                    done
                fi
                env'\''' 2>> "$results/login.log" |
        grep -E '^(GTK_IM_MODULE|QT_IM_MODULE|XMODIFIERS|INPUT_METHOD)=' | sort
}
selects_nimfx=$'GTK_IM_MODULE=nimfx\nQT_IM_MODULE=nimfx\nXMODIFIERS=@im=nimfx'

# Deletes what the search in the guide reports, as the guide says.
remove_old_settings() {
    local file line
    while IFS=: read -r file line _; do
        case $file in
        '') ;;
        */autostart/*) rm -f "$file" ;;
        */.xinputrc)
            rm -f "$file"
            im-config -n nimfx >> "$results/im-config.log" 2>&1
            ;;
        # Keep the line, so that the other line numbers stay right.
        *) sed -i "${line}s/.*//" "$file" ;;
        esac
    done <<< "$(follow 'grep -rnE')"
}

# check_login NAME: sets up the desktop next to the old settings of NAME.
check_login() {
    local type variables
    leave_old_settings "$1"
    if [[ $1 == nimf ]]; then
        rm "$XDG_CONFIG_HOME/environment.d/nimf.conf"
        ln -s /etc/input.d/nimf.conf "$XDG_CONFIG_HOME/environment.d/50-input.conf"
        # shellcheck disable=SC2016
        echo 'export $(/usr/lib/systemd/user-environment-generators/30-systemd-environment-d-generator)' \
            >> "$HOME/.xprofile"
        # im-config does not change a file that it did not write.
        if command -v im-config > /dev/null; then echo 'run_im nimf' > "$HOME/.xinputrc"; fi
    fi
    if [[ $(login_variables wayland) != *"XMODIFIERS=@im=$1" ]]; then
        fail "$1: the old settings do not select $1, so this test proves nothing"
    fi
    set_up_desktop
    remove_old_settings
    for type in wayland x11; do
        variables=$(login_variables "$type")
        if [[ $variables == "$selects_nimfx" ]]; then
            pass "$1: a new $type session selects nimfx"
        else
            fail "$1: a new $type session has: ${variables//$'\n'/ }"
        fi
    done
    if [[ $(sed -n 's/^Exec=//p' /etc/xdg/autostart/nimfx-autostart.desktop \
            "$XDG_CONFIG_HOME"/autostart/*.desktop 2> /dev/null) == nimfx ]]; then
        pass "$1: only nimfx starts at login"
    else
        fail "$1: not only nimfx starts at login: $(ls "$XDG_CONFIG_HOME/autostart")"
    fi
}

# check_rime NAME
check_rime() {
    if [[ $(cat "$XDG_CONFIG_HOME/nimfx/rime/default.custom.yaml") == "$1" ]]; then
        pass "$1: Nimfx has the Rime files"
    else
        fail "$1: the Rime files are not in ~/.config/nimfx/rime"
    fi
}

# Starts the daemon and a program with the variables of the new session.
start_typing() {
    local variables
    mapfile -t variables < <(login_variables wayland)
    # Rime deploys its dictionaries on the first run, which is slow.
    gsettings set org.nimfx.engines.nimfx-rime active-engine false
    start_daemon
    wait_for 20 nimfx_is_ready 'nimfx_wayland_start' || { fail 'the daemon did not start'; return 1; }
    start_probe nimfx-entry-probe "${variables[@]}" GDK_BACKEND=wayland ||
        { fail 'the window did not get the focus'; return 1; }
    sleep 0.5
}

stop_typing() {
    cp "$probe_log" "$results/$1.log"
    kill "$probe_pid" "$nimfx_pid" 2> /dev/null
    wait_for 5 is_gone "$probe_pid"
    wait_for 5 is_gone "$nimfx_pid"
}

# type_keys EXPECTED NAME KEY...: types the keys and a space.
type_keys() {
    local expected=$1 name=$2
    shift 2
    inject tap "$@" $KEY_SPACE
    expect_text "$expected" "$name"
}
press_shift_space() {
    inject down $KEY_LEFTSHIFT
    inject tap $KEY_SPACE
    inject up $KEY_LEFTSHIFT
}

# The keys for 한: "mfs" on Sebeolsik 390, "gks" on Dubeolsik
sebeolsik_han=("$KEY_M" "$KEY_F" "$KEY_S")
dubeolsik_han=("$KEY_G" "$KEY_K" "$KEY_S")

echo '-- packages'
for package in fcitx5 fcitx5-hangul fcitx5-mozc ibus-hangul; do
    if ! grep -qx "$package" /migration/installed-before; then
        fail "$package was not installed before, so this test proves nothing"
    elif is_installed "$package"; then
        fail "the guide does not remove $package"
    else
        pass "the guide removes $package"
    fi
done
for package in ibus nimfx; do
    if is_installed "$package"; then pass "$package stays installed"; else fail "$package is gone"; fi
done
# shellcheck disable=SC2016
if diff <(sed -n '/^```/,/^```/p' ../../../INSTALL.md) \
        <(sed -n '/^```/,/^```/p' ../../../INSTALL-ko.md) > "$results/languages.log"; then
    pass 'both languages of the guide have the same commands'
else
    fail 'INSTALL.md and INSTALL-ko.md have different commands'
fi

start_kwin wayland-migration 800 600 || { fail 'KWin did not start'; exit; }
start_injector || { fail 'the injector did not start'; exit; }

echo '-- from IBus'
use_home from-ibus
check_login ibus
check_rime ibus
follow 'shortcuts-to-lang'
if start_typing; then
    type_keys 'gks ' 'ibus: starts in English' "${dubeolsik_han[@]}"
    inject tap $KEY_HANGUL
    type_keys 'gks 한 ' 'ibus: keeps the Korean layout' "${sebeolsik_han[@]}"
    press_shift_space
    type_keys 'gks 한 gks ' 'ibus: Shift+Space switches to English' "${dubeolsik_han[@]}"
    press_shift_space
    type_keys 'gks 한 gks 한 ' 'ibus: Shift+Space switches back to Korean' "${sebeolsik_han[@]}"
    stop_typing ibus
fi

echo '-- from Nimf'
use_home from-nimf
export GSETTINGS_BACKEND=dconf
dconf write /org/nimf/engines/default-engine "'nimf-libhangul'"
dconf write /org/nimf/engines/nimf-libhangul/get-method-infos "'39'"
mkdir -p "$XDG_CONFIG_HOME/nimf/rime"
echo nimf > "$XDG_CONFIG_HOME/nimf/rime/default.custom.yaml"
follow 'dconf dump /org/nimf/'
check_login nimf
check_rime nimf
if start_typing; then
    type_keys '한 ' 'nimf: keeps the default language and the Korean layout' "${sebeolsik_han[@]}"
    stop_typing nimf
fi
export GSETTINGS_BACKEND=keyfile

echo '-- from Fcitx5'
use_home from-fcitx5
check_login fcitx5
check_rime fcitx5
stop_session
# KWin started Fcitx5 before. This program ignores the variables.
# shellcheck disable=SC2016
printf '%s\n' '[Wayland]' 'InputMethod[$e]=/usr/share/applications/org.fcitx.Fcitx5.desktop' \
    > "$XDG_CONFIG_HOME/kwinrc"
follow 'kwriteconfig6'
gsettings set org.nimfx.engines.nimfx-rime active-engine false
rm -f "$XDG_RUNTIME_DIR/nimfx/socket"
if ! start_kwin wayland-migration-kde 800 600 || ! start_injector; then
    fail 'KWin did not start'
elif ! wait_for 20 test -S "$XDG_RUNTIME_DIR/nimfx/socket"; then
    fail 'fcitx5: KWin does not start nimfx'
elif ! start_probe nimfx-entry-probe GTK_IM_MODULE=wayland GDK_BACKEND=wayland; then
    fail 'the window did not get the focus'
else
    sleep 1
    inject tap $KEY_HANGUL
    type_keys '한 ' 'fcitx5: KWin passes the input to nimfx' "${dubeolsik_han[@]}"
fi
