#!/bin/bash
set -euo pipefail
# shellcheck source=tests/memory/flags.sh
source /src/tests/memory/flags.sh
cp /src/memory-analysis.log /results/analysis.log
cp /src/libnimfx/test-memory.log /results/core-unit.log
if [[ $NIMFX_CHECK_MODE == analyze ]]; then
    echo 'PASS static analysis and unit tests'
    exit
fi
export ASAN_OPTIONS="$ASAN_OPTIONS:log_path=/results/asan"
export NO_AT_BRIDGE=1
export GDK_BACKEND=x11 GSK_RENDERER=cairo GDK_DISABLE=gl,vulkan GTK_A11Y=none
if ! pkg-config --atleast-version=4.18 gtk4; then
    export GDK_DEBUG=gl-disable,vulkan-disable
fi
status=0
bash /src/tests/mozc/session.sh || status=1
profile=$(mktemp -d /tmp/nimfx-memory-XXXXXX)
mkdir -m 700 "$profile/config" "$profile/runtime"
xvfb-run -a -s '-screen 0 1280x800x24 -nolisten tcp' \
    env XDG_CONFIG_HOME="$profile/config" XDG_RUNTIME_DIR="$profile/runtime" \
    dbus-run-session -- bash /src/tests/memory/lifecycle.sh || status=1
if grep -Erq 'ERROR: (AddressSanitizer|LeakSanitizer)|runtime error:' /results; then
    echo 'FAIL: sanitizer diagnostics' >&2
    status=1
fi
exit "$status"
