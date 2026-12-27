#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Only a regular file in a fresh directory is formatted on the host.
set -eu
umask 077
ulimit -c 0
fs=${2:-ext4}
if [ "$#" -lt 1 ] || [ "$#" -gt 2 ] || [ ! -x "$1" ] ||
   { [ "$fs" != ext4 ] && [ "$fs" != f2fs ]; }; then
	echo "usage: $0 /path/to/uml/linux [ext4|f2fs]" >&2
	exit 2
fi
linux=$(realpath "$1")
src=$(dirname "$0")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
"${HOSTCC:-cc}" -std=gnu11 -static -Os -Wall -Werror "$src/init.c" -o "$work/init"
(
	cd "$work" || exit 1
	if [ "$fs" = ext4 ]; then
		# Avoid ext4 features introduced after Linux 5.10.
		truncate -s 16M disk
		mkfs.ext4 -q -b 4096 -m 0 -O '^orphan_file,^metadata_csum_seed' disk
	else
		truncate -s 128M disk
		mkfs=${MKFS_F2FS:-mkfs.f2fs}
		if [ -z "${MKFS_F2FS:-}" ] && ! command -v "$mkfs" >/dev/null; then
			mkfs=make_f2fs
		fi
		"$mkfs" -q disk
	fi
	printf 'init\ndisk\n' | cpio -o -H newc --owner 0:0 --quiet > initrd
)
result=0
(
	cd "$work" || exit 1
	export HOME="$PWD" TMPDIR="$PWD"
	exec timeout -k 3s 45s "$linux" mem=512M root=/dev/ram0 initrd="$PWD/initrd" \
		con=null con0=fd:0,fd:1 console=tty0 panic=1 umid=hmdfs -- hmdfs-test "$fs" \
		</dev/null > boot.log 2>&1
) || result=$?
log="$work/boot.log"
if [ "$result" -ne 0 ] || ! grep -aqE 'HMDFS_TEST pass [0-9]+ 0' "$log" ||
   grep -aqE 'HMDFS_TEST failed|BUG:|WARNING:|Kernel panic|Oops:' "$log" ||
   grep -aiqE 'example\.app|/sample/|/testvol|/examplecache|/testcloud' "$log"; then
	echo "HMDFS guest failed (exit $result); line and errno if available:" >&2
	grep -aoE 'HMDFS_TEST failed [0-9]+ [0-9]+' "$log" >&2 || :
	exit 1
fi
grep -aoE 'HMDFS_TEST pass [0-9]+' "$log"
