#!/bin/sh
#
# Builds and runs the tests of the paths in an ini file (tst_iniconfig.cpp, iniconfig.cpp): IniConfig::getPath and
# IniConfig::hasPathRoot.  The tests are listed in tests/readme.md.
#
#   tests/run-iniconfig-tests.sh
#
# They need Qt 6 (QtCore, QtWidgets and QtTest), and use their own temporary folder.  The release of the Lib tested is the
# first line of the output.

set -eu

here=$(cd "$(dirname "$0")" && pwd)
lib=$(cd "$here/.." && pwd)

release=$(git -C "$lib" rev-parse --short HEAD 2>/dev/null || echo unknown)
if [ -n "$(git -C "$lib" status --porcelain 2>/dev/null)" ]; then
    echo "Release $release (with uncommitted changes)"
else
    echo "Release $release"
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

moc="$(qmake6 -query QT_INSTALL_LIBEXECS)/moc"
qtcflags=$(pkg-config --cflags Qt6Core Qt6Widgets Qt6Test)
qtlibs=$(pkg-config --libs Qt6Core Qt6Widgets Qt6Test)

"$moc" "$here/tst_iniconfig.cpp" -o "$work/tst_iniconfig.moc"
g++ -std=gnu++17 -fPIC -I"$lib" -I"$work" $qtcflags \
    "$here/tst_iniconfig.cpp" "$lib/iniconfig.cpp" -o "$work/tst_iniconfig" $qtlibs

QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen} "$work/tst_iniconfig"
