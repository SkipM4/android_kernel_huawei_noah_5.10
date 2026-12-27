#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Boot a private initramfs under a prebuilt User-Mode Linux kernel.
set -eu
umask 077
ulimit -c 0
if [ "$#" -ne 1 ] || [ ! -x "$1" ]; then
	echo "usage: $0 /path/to/uml/linux" >&2
	exit 2
fi
linux=$(realpath "$1")
src=$(dirname "$0")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
"${HOSTCC:-cc}" -std=gnu11 -static -Os -Wall -Werror "$src/init.c" -o "$work/init"
(
	cd "$work" || exit 1
	printf 'init\n' | cpio -o -H newc --owner 0:0 --quiet > initrd
)
result=0
(
	cd "$work" || exit 1
	export HOME="$PWD" TMPDIR="$PWD"
	# Keep UML's implicit root argument out of the guest init's argv.
	exec timeout -k 3s 30s "$linux" mem=128M root=/dev/ram0 initrd="$PWD/initrd" con=null \
		con0=fd:0,fd:1 console=tty0 panic=1 umid=sharefs -- sharefs-test \
		</dev/null > boot.log 2>&1
) || result=$?
log="$work/boot.log"
if [ "$result" -ne 0 ] || ! grep -aqE 'SHAREFS_TEST pass [0-9]+ 0' "$log" ||
   grep -aqE 'SHAREFS_TEST failed|BUG:|WARNING:|Kernel panic|[Ee]xample\.[Aa]pp|/back/|/shared/' "$log"; then
	echo "ShareFS guest failed (exit $result); line and errno if available:" >&2
	grep -aoE 'SHAREFS_TEST failed [0-9]+ [0-9]+' "$log" >&2 || :
	exit 1
fi
grep -aoE 'SHAREFS_TEST pass [0-9]+' "$log"
