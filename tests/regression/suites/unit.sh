#!/bin/bash
# "make check" of the build tree, with this distribution's libraries.
set -uo pipefail
cd "$(dirname "$0")" || exit 1
# shellcheck source=tests/regression/suites/lib.sh
source ./lib.sh
build=${NIMFX_BUILD_TREE:-/src}
[[ -e $build/Makefile ]] || { fail "no build tree in $build"; exit; }
start_xvfb || { fail 'Xvfb did not start'; exit; }

unset GSETTINGS_BACKEND
if make -C "$build" check > "$results/make-check.log" 2>&1; then
    pass "$(grep -c '^PASS: ' "$results/make-check.log") unit test programs pass"
else
    fail "unit tests: $(grep -E '^(FAIL|ERROR): ' "$results/make-check.log" | tr '\n' ' ')"
    find "$build/" -name test-suite.log -exec grep -lE '^# (FAIL|ERROR): +[1-9]' {} + |
        while read -r log; do tail -n 40 "$log"; done
fi

# The version script edits the files of all package formats.
mkdir -p "$session/version/debian"
cp "$build"/{configure.ac,nimfx.spec,PKGBUILD,update-version.sh} "$session/version/"
cp "$build/debian/changelog" "$session/version/debian/"
cd "$session/version" || exit 1
# The second run starts from the form that the first one wrote.
for version in 9.8.7 9.8.8; do
    if bash update-version.sh "$version" &&
       (($(grep -lF "$version" configure.ac nimfx.spec PKGBUILD debian/changelog | wc -l) == 4)); then
        pass "update-version.sh sets $version everywhere"
    else
        fail "update-version.sh misses a file for $version"
    fi
done
sed -i 's/^pkgver=/version=/' PKGBUILD
if bash update-version.sh 9.8.9 2>/dev/null; then
    fail 'update-version.sh hides a file that it cannot update'
else
    pass 'update-version.sh reports a file that it cannot update'
fi
