# shellcheck shell=bash
# Takes the commands of the migration tests from INSTALL.md, so that a test fails
# when the guide is wrong. Sourced by migrate.sh and the migration suite.

guide=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/INSTALL.md

# guide_commands TEXT [LABEL]: prints the only code block that contains TEXT.
# With LABEL, prints only the part below that comment, for example "# Fedora".
guide_commands() {
    awk -v text="$1" -v label="${2:-}" '
        /^```/ {
            if (inside && found) { printf "%s", block; count++ }
            inside = !inside; block = ""; found = 0; selected = (label == "")
            next
        }
        !inside { next }
        index($0, text) { found = 1 }
        label != "" && /^# / { selected = ($0 == "# " label); next }
        selected { block = block $0 "\n" }
        END { exit count != 1 }
    ' "$guide" || { echo "INSTALL.md must have one code block with: $1" >&2; return 1; }
}

is_installed() {
    if command -v dpkg-query > /dev/null; then
        [[ $(dpkg-query -W -f '${db:Status-Status}' "$1" 2> /dev/null) == installed ]]
    elif command -v pacman > /dev/null; then
        pacman -Qq "$1" > /dev/null 2>&1
    else
        rpm -q "$1" > /dev/null 2>&1
    fi
}
