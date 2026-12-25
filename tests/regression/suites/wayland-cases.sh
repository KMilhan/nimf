# shellcheck shell=bash
# Cases shared by the compositor suites. They need a running daemon, an entry
# probe that talks to the compositor's input method, and an injector.
#
# The probe window covers the output, with the entry along its top edge.

OUTPUT_WIDTH=800
OUTPUT_HEIGHT=600

case_composition() {
    mark
    inject tap $KEY_G $KEY_K $KEY_S
    if wait_for 5 logged 'preedit 한'; then
        pass 'shows the composed syllable as preedit'
    else
        fail "no preedit for a composed syllable: $(since_mark | tr '\n' ',')"
    fi
    inject tap $KEY_SPACE
    expect_text '한 ' 'commits the syllable'
}

# The key press that empties the preedit is consumed, so only a repeat by the
# daemon can delete the committed text.
case_repeat() {
    local committed
    clear_entry || fail 'cannot clear the entry'
    mark
    inject down $KEY_Z
    sleep 1.6
    inject up $KEY_Z
    inject tap $KEY_SPACE
    sleep 0.5
    committed=$(last_text)
    if [[ $committed =~ ^ㅋㅋㅋ+\ $ ]]; then
        pass "repeats a held key: $committed"
    else
        fail "a held key does not repeat: '$committed'"
    fi

    sleep 0.6
    if text_is "$committed"; then
        pass 'stops repeating on release'
    else
        fail "still repeats after the release: '$(last_text)'"
    fi

    inject tap $KEY_G $KEY_K
    inject down $KEY_BACKSPACE
    if wait_for 5 text_is ''; then
        pass 'held Backspace goes on from the preedit to the text'
    else
        fail "held Backspace stops at the preedit: '$(last_text)'"
    fi
    inject up $KEY_BACKSPACE
}

# case_click_while_composing told|untold
#
# A client tells its compositor that a click changed the text. sway passes this
# on, so the daemon commits at once. KWin does not pass it on through
# input-method-v1, so the composition just goes on at the new position.
case_click_while_composing() {
    clear_entry || fail 'cannot clear the entry'
    inject tap $KEY_G $KEY_K $KEY_SPACE
    wait_for 5 text_is '하 ' || fail "setup: '$(last_text)'"
    mark
    inject tap $KEY_G $KEY_K $KEY_S
    wait_for 5 logged 'preedit 한' || fail 'setup: no preedit'
    # On the first character, which moves the cursor. The client decides
    # whether the syllable lands at the old or at the new position.
    inject click 12 17 "$OUTPUT_WIDTH" "$OUTPUT_HEIGHT"
    if [[ $1 == untold ]]; then
        sleep 0.3
        inject tap $KEY_SPACE
    fi
    if wait_for 5 both_syllables_committed; then
        pass "keeps the syllable when a click moves the cursor: $(last_text)"
    else
        fail "a click loses the syllable: '$(last_text)'"
    fi
    if wait_for 2 preedit_is_clear; then
        pass 'clears the preedit after the click'
    else
        fail "stale preedit after the click: $(since_mark | grep '^preedit' | tail -n 1)"
    fi
}
both_syllables_committed() { [[ $(last_text) == *한* && $(last_text) == *하* ]]; }
preedit_is_clear() { [[ $(since_mark | grep '^preedit' | tail -n 1) == 'preedit ' ]]; }

# Return moves the focus to a button while the key is down.
case_release_after_focus_change() {
    local presses
    clear_entry || fail 'cannot clear the entry'
    mark
    inject down $KEY_ENTER
    wait_for 5 logged 'focus button' || fail 'setup: Return does not reach the client'
    sleep 1.5
    inject up $KEY_ENTER
    if wait_for 5 logged 'up Return'; then
        pass 'the client gets the release after the text input is gone'
    else
        fail 'the client never gets the release'
    fi
    sleep 0.3
    presses=$(count_logged 'down Return')
    sleep 1
    if (($(count_logged 'down Return') == presses)); then
        pass 'the client does not repeat the released key'
    else
        fail "the client repeats a stuck key: $(count_logged 'down Return') presses"
    fi

    # Shift+Tab, back to the entry.
    inject down $KEY_LEFTSHIFT
    inject tap $KEY_TAB
    inject up $KEY_LEFTSHIFT
    wait_for 5 logged 'focus entry' || fail 'cannot focus the entry again'
    sleep 0.3
    inject tap $KEY_G $KEY_K $KEY_S $KEY_SPACE
    expect_text '한 ' 'composes again after the focus returns'
}

# The toolkit tells the compositor, which tells the daemon.
case_password_field() {
    kill "$probe_pid" 2>/dev/null
    wait "$probe_pid" 2>/dev/null
    if start_probe nimfx-entry-probe PROBE_PASSWORD=purpose \
        GTK_IM_MODULE=wayland GDK_BACKEND=wayland; then
        sleep 0.5
        case_password 'input method protocol'
    else
        fail 'the password window did not get the focus'
    fi
}

# run_wayland_cases told|untold
run_wayland_cases() {
    case_composition
    case_repeat
    case_click_while_composing "$1"
    case_release_after_focus_change
    case_password_field
    if kill -0 "$nimfx_pid" 2>/dev/null; then
        pass 'the daemon survives'
    else
        fail 'the daemon died'
    fi
    if grep -E 'CRITICAL|ERROR' "$results/nimfx.log" | grep -v rime; then
        fail 'the daemon logged critical messages'
    fi
}
