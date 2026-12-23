#!/bin/bash
# Builds the distribution package of a source tree and installs it.
# Usage: build-package.sh SOURCE_DIR
set -euo pipefail
source /etc/os-release
source_dir=$1
work=$(mktemp -d)
version=$(sed -n 's/^Version: *//p' "$source_dir/nimf.spec")

# Some build images also run "make install", which would hide missing files.
if [[ -e /usr/local/bin/nimf ]]; then
    make -C /src uninstall
    rm -f /usr/local/share/glib-2.0/schemas/gschemas.compiled
fi
left=$(find /usr/local /etc -name '*nimf*' ! -type d)
if [[ -n $left ]]; then
    echo "The build image leaves files behind: $left" >&2
    exit 1
fi

case "$ID" in
debian|ubuntu)
    cp -r "$source_dir" "$work/nimf"
    (cd "$work/nimf" && dpkg-buildpackage -b -us -uc)
    apt-get install -y --no-install-recommends "$work"/nimf_*.deb
    ;;
fedora|opensuse*)
    mkdir -p "$work/rpm/SOURCES"
    cp -r "$source_dir" "$work/nimf-$version"
    tar -C "$work" -czf "$work/rpm/SOURCES/nimf-$version.tar.gz" "nimf-$version"
    rpmbuild -bb --define "_topdir $work/rpm" "$source_dir/nimf.spec"
    mapfile -t packages < <(find "$work/rpm/RPMS" -name '*.rpm' ! -name '*-debug*')
    if [[ $ID == fedora ]]; then
        dnf install -y "${packages[@]}"
    else
        zypper --non-interactive --no-gpg-checks install --allow-unsigned-rpm "${packages[@]}"
    fi
    ;;
arch)
    # PKGBUILD fetches a release tag. Put this tree where makepkg expects it.
    mkdir -p "$work/src"
    cp -r "$source_dir" "$work/src/nimf"
    cp "$source_dir/PKGBUILD" "$work/"
    chmod 755 "$work"
    chown -R builduser "$work"
    su builduser -c "cd '$work' && makepkg --noextract --nodeps --noconfirm"
    mapfile -t packages < <(find "$work" -maxdepth 1 -name 'nimf-*.pkg.tar*' ! -name '*-debug-*')
    pacman -U --noconfirm "${packages[@]}"
    ;;
esac
ldconfig
rm -rf "$work"
