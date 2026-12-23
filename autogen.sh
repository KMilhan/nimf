#!/bin/sh
# Generate autotools build scripts and optionally run configure.
set -e

test -n "$srcdir" || srcdir=`dirname "$0"`
test -n "$srcdir" || srcdir=.

olddir=`pwd`
cd "$srcdir"

rm -rf autom4te.cache
rm -f aclocal.m4 ltmain.sh
mkdir -p m4

for tool in pkg-config libtoolize gtkdocize autopoint autoreconf; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "$tool not found, please install the corresponding development package" >&2
        exit 1
    fi
done

pkg-config --print-errors "glib-2.0 >= 2.72"
gtkdocize --copy
autoreconf --force --install --verbose

cd "$olddir"
if test -z "$NOCONFIGURE"; then
    exec "$srcdir/configure" "$@"
fi
