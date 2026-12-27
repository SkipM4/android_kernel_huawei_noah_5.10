#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Export the reviewed HMDFS tree only, never a working copy or a full kernel.
set -eu
umask 077
if [ "$#" -ne 3 ] || { [ "$1" != board ] && [ "$1" != uml ]; }; then
	echo "usage: $0 board|uml /path/to/oh41-linux-git NEW_DIRECTORY" >&2
	exit 2
fi
here=$(dirname "$(realpath "$0")")
export GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
tree=3f8892c5317f9fe54004c6c28b0b6eae2083f417
if [ "$(git -C "$2" rev-parse --verify HEAD:fs/hmdfs)" != "$tree" ]; then
	echo 'Expected the reviewed OpenHarmony 4.1 fs/hmdfs tree' >&2
	exit 1
fi
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
git -C "$2" archive --format=tar "$tree" > "$work/source.tar"
mkdir "$work/source"
tar -C "$work/source" -xf "$work/source.tar"
patch -d "$work/source" -s -p1 --batch --fuzz=0 < "$here/board.patch"
if [ "$1" = uml ]; then
	patch -d "$work/source" -s -p1 --batch --fuzz=0 < "$here/uml.patch"
fi
cp "$here/appid.c" "$work/source/authority/config.c"
# Refuse existing destinations, in particular the device tree's fs/hmdfs.
mkdir -- "$3"
cp -R -- "$work/source/." "$3/"
