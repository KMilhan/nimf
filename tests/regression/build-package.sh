#!/bin/bash
# Builds the distribution package of a source tree and installs it.
# Usage: build-package.sh SOURCE_DIR
set -euo pipefail
source /etc/os-release
source_dir=$1
work=$(mktemp -d)
version=$(sed -n 's/^Version: *//p' "$source_dir/nimfx.spec")

# Some build images also run "make install", which would hide missing files.
if [[ -e /usr/local/bin/nimfx ]]; then
    make -C /src uninstall
    rm -f /usr/local/share/glib-2.0/schemas/gschemas.compiled
fi
left=$(find /usr/local /etc -name '*nimfx*' ! -type d)
if [[ -n $left ]]; then
    echo "The build image leaves files behind: $left" >&2
    exit 1
fi

# A nimfx package must remove nimf. Install empty packages with the old names
# first. The package suite then checks that they are gone. Their version is
# higher than that of nimfx, because nimf must go whatever its version is.
old=$work/old
mkdir -p "$old"
case "$ID" in
debian|ubuntu)
    for name in nimf nimf-i18n; do
        depends=
        if [[ $name == nimf-i18n ]]; then depends='Depends: nimf (= 99)'; fi
        mkdir -p "$old/$name/DEBIAN"
        printf '%s\n' "Package: $name" 'Version: 99' 'Architecture: all' \
            'Maintainer: Test <test@localhost>' ${depends:+"$depends"} \
            'Description: old package' > "$old/$name/DEBIAN/control"
        if [[ $name == nimf ]]; then
            # apt leaves the configuration files of a removed package in /etc.
            mkdir -p "$old/nimf/etc/input.d"
            printf '%s\n' GTK_IM_MODULE=nimf QT_IM_MODULE=nimf XMODIFIERS=@im=nimf \
                > "$old/nimf/etc/input.d/nimf.conf"
            echo /etc/input.d/nimf.conf > "$old/nimf/DEBIAN/conffiles"
        fi
        dpkg-deb --build "$old/$name"
    done
    dpkg -i "$old/nimf.deb" "$old/nimf-i18n.deb"
    ;;
fedora|opensuse*)
    printf '%s\n' 'Name: nimf' 'Version: 99' 'Release: 1' 'Summary: Old package' \
        'License: MIT' 'BuildArch: noarch' '%description' 'Old package.' \
        '%package devel' 'Summary: Old package' 'Requires: nimf = 99' \
        '%description devel' 'Old package.' '%files' '%files devel' > "$old/nimf.spec"
    rpmbuild -bb --define "_topdir $old" "$old/nimf.spec"
    # rpm refuses unsigned packages on Fedora 45.
    rpm -i --nosignature "$old"/RPMS/noarch/nimf-*.rpm
    ;;
arch)
    # The package that provides nimf can have another name.
    printf '%s\n' 'pkgname=nimf-gtk' 'pkgver=99' 'pkgrel=1' "arch=('any')" \
        "provides=('nimf')" 'package() { :; }' > "$old/PKGBUILD"
    chmod 755 "$work"
    chown -R builduser "$old"
    su builduser -c "cd '$old' && makepkg --noconfirm"
    pacman -U --noconfirm "$old"/nimf-*.pkg.tar*
    ;;
esac

case "$ID" in
debian|ubuntu)
    cp -r "$source_dir" "$work/nimfx"
    (cd "$work/nimfx" && dpkg-buildpackage -b -us -uc)
    apt-get install -y --no-install-recommends "$work"/nimfx_*.deb
    ;;
fedora|opensuse*)
    mkdir -p "$work/rpm/SOURCES"
    cp -r "$source_dir" "$work/nimfx-$version"
    tar -C "$work" -czf "$work/rpm/SOURCES/nimfx-$version.tar.gz" "nimfx-$version"
    rpmbuild -bb --define "_topdir $work/rpm" "$source_dir/nimfx.spec"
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
    cp -r "$source_dir" "$work/src/nimfx"
    cp "$source_dir/PKGBUILD" "$work/"
    chown -R builduser "$work"
    su builduser -c "cd '$work' && makepkg --noextract --nodeps --noconfirm"
    mapfile -t packages < <(find "$work" -maxdepth 1 -name 'nimfx-*.pkg.tar*' ! -name '*-debug-*')
    # With --noconfirm, pacman refuses to remove nimf. Answer its question.
    pacman -U "${packages[@]}" < <(yes)
    ;;
esac
ldconfig
rm -rf "$work"
