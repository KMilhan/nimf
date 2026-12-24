#!/bin/bash

if [ $# -ne 1 ]; then
    echo "Usage: $0 <version>"
    exit 1
fi

VERSION=$1

# Update configure.ac
sed -i -E "s/AC_INIT\(\[?nimfx\]?, \[?[^])]+\]?\)/AC_INIT([nimfx], [$VERSION])/" configure.ac

# Update debian/changelog
sed -i "1s/.*/nimfx ($VERSION) unstable; urgency=medium/" debian/changelog

# Update nimfx.spec
sed -i "s/^Version:.*$/Version:  $VERSION/" nimfx.spec

# Update PKGBUILD
sed -i "s/^pkgver=.*$/pkgver=$VERSION/" PKGBUILD

# sed succeeds even when nothing matches, so check every file.
grep -qF "AC_INIT([nimfx], [$VERSION])" configure.ac &&
grep -qF "nimfx ($VERSION)" debian/changelog &&
grep -qxF "Version:  $VERSION" nimfx.spec &&
grep -qxF "pkgver=$VERSION" PKGBUILD || {
    echo "Could not update every version to $VERSION" >&2
    exit 1
}

# Create git tag
# git tag -a "v$VERSION" -m "Release version $VERSION"
