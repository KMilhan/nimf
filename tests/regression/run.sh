#!/bin/bash
# Builds and installs the package of a distribution in a container and runs the
# regression suites on it. Usage: run.sh DISTRO [SUITE...]
set -euo pipefail
cd "$(dirname "$0")/../.."
distros=(ubuntu.2204 ubuntu.2404 ubuntu.2604 debian.bookworm debian.trixie
         fedora.latest opensuse arch)
distro=${1:-}
if [[ -z $distro || " ${distros[*]} " != *" $distro "* ]]; then
    echo "Usage: bash tests/regression/run.sh DISTRO [SUITE...]" >&2
    echo "Distributions: ${distros[*]}" >&2
    exit 2
fi
shift
optional=
# Leap may lack sway.
if [[ $distro == opensuse ]]; then optional=sway; fi

mkdir -p build
results=$(mktemp -d "$PWD/build/regression-$distro-XXXXXX")
echo "Results: $results"

# Some hosts cannot reach the mirrors from a container network. This affects
# builds only.
network=()
if [[ -n ${BUILD_NETWORK:-} ]]; then network=(--network "$BUILD_NETWORK"); fi

# build IMAGE LOG [OPTION...]
build() {
    local image=$1 log=$results/$2
    shift 2
    if ! podman build "${network[@]}" -t "$image" "$@" . > "$log" 2>&1; then
        tail -n 60 "$log"
        echo "FAIL: cannot build $image, see $log" >&2
        exit 1
    fi
}
base=nimfx-regression-$distro:base
image=nimfx-regression-$distro:test
build "$base" base-build.log --pull -f ".docker/$distro.Dockerfile"
build "$image" build.log --build-arg "BASE_IMAGE=$base" -f tests/regression/Dockerfile

container=$(podman create --init --network none --cap-drop ALL \
    --security-opt no-new-privileges --shm-size 256m \
    --env "NIMFX_OPTIONAL_SUITES=$optional" \
    "$image" bash /nimfx/tests/regression/run-suites.sh "$@")
# Called by the EXIT trap, including after interrupts.
# shellcheck disable=SC2329
cleanup() {
    local status=$?
    trap - EXIT
    podman stop --time 5 "$container" >/dev/null || true
    if podman cp "$container:/results/." "$results/"; then
        podman rm "$container" >/dev/null || true
    else
        echo "Could not copy results; container retained: $container" >&2
    fi
    echo "Results: $results"
    exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
status=0
timeout --foreground --kill-after=10 1800 podman start --attach "$container" \
    > "$results/suites.log" 2>&1 || status=$?
cat "$results/suites.log"
exit "$status"
