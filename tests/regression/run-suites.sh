#!/bin/bash
# Runs the suites on the installed package. Usage: run-suites.sh [SUITE...]
# NIMFX_OPTIONAL_SUITES lists suites that may be skipped.
set -uo pipefail
suites_dir=$(dirname "$0")/suites
export NIMFX_RESULTS=${NIMFX_RESULTS:-/results}
suites=("$@")
if ((${#suites[@]} == 0)); then suites=(package migration unit daemon ibus toolkits kwin sway); fi

summary=()
failed=0
for suite in "${suites[@]}"; do
    echo "=== $suite"
    status=0
    timeout --kill-after=10 600 dbus-run-session -- \
        bash "$suites_dir/$suite.sh" 2> "$NIMFX_RESULTS/$suite-stderr.log" || status=$?
    if ((status == 0)); then
        summary+=("PASS $suite")
    elif ((status == 77)) && [[ " ${NIMFX_OPTIONAL_SUITES:-} " == *" $suite "* ]]; then
        summary+=("SKIP $suite")
    else
        summary+=("FAIL $suite (status $status)")
        failed=1
        tail -n 20 "$NIMFX_RESULTS/$suite-stderr.log"
    fi
done

echo '=== summary'
printf '%s\n' "${summary[@]}"
exit "$failed"
