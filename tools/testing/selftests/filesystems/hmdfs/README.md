# Isolated OpenHarmony 4.1 HMDFS test

This experiment does **not** replace the Android driver in this kernel. It
uses a pinned copy of the OpenHarmony `kernel_linux_5.10` 4.1 release's
`fs/hmdfs` (tested at `a264e3cc22`) and this tree's `fs/sharefs`. Do not run
the guest init on a phone or host, or point a formatter at a real device.

`prepare.sh` checks the Git tree ID, exports the committed files rather
than any working edits, and refuses an existing destination. The source
repository must already have the subtree and its blobs locally; a partial
clone with missing objects is insufficient. No download or build is done by
the script. Both variants apply `board.patch` and use `appid.c` as
`authority/config.c`. The `uml` variant then accounts for different xattr
and rename signatures on upstream 5.10.276. Neither patch is for the
Android HMDFS tree.

## Reproduce on x86-64 Linux

Start at the root of this kernel repository. Set `OH41` to the local
OpenHarmony Git repository and `UML_SRC` to a **fresh disposable** upstream
Linux 5.10.276 source directory. The commands append two entries to that
directory's build files; use it only once. Use an executable temporary
filesystem with sufficient space for the UML memory file. The test needs
Git, patch, tar, a kernel build toolchain, static libc, GNU cpio, timeout,
e2fsprogs and f2fs-tools (`mkfs.f2fs`, `make_f2fs` or `MKFS_F2FS` set to an
absolute executable path). No root privileges or host mounts are needed.

```sh
set -eu
umask 077
t="$PWD/tools/testing/selftests/filesystems/hmdfs"
src=$(realpath "${UML_SRC:?}")
test "$src" != "$(realpath .)"
test ! -e "$src/fs/sharefs"
out=$(mktemp -d)
"$t/prepare.sh" uml "${OH41:?}" "$src/fs/hmdfs"
cp -R fs/sharefs "$src/fs/sharefs"
printf '\nsource "fs/sharefs/Kconfig"\n\nsource "fs/hmdfs/Kconfig"\n' >> "$src/fs/Kconfig"
printf '\nobj-$(CONFIG_SHARE_FS) += sharefs/\n\nobj-$(CONFIG_HMDFS_FS) += hmdfs/\n' >> "$src/fs/Makefile"
build_um() {
    make -C "$src" O="$out" ARCH=um SUBARCH=x86_64 HOSTCC=gcc CC=gcc \
        LLVM= LLVM_IAS= KCFLAGS='-std=gnu11 -Wno-attributes' \
        HOSTCFLAGS='-std=gnu11 -O2' "$@"
}
build_um KCONFIG_ALLCONFIG="$t/uml.config" allnoconfig
build_um -j6 linux
"$t/run.sh" "$out/linux" ext4
"$t/run.sh" "$out/linux" f2fs
```

The runner formats only a newly created regular file, puts it and a static
PID 1 into an initramfs, and boots UML with a timeout. The guest checks the
RAM disk's device type and number before loading that image. The network
stack and TLS are built for HMDFS, but UML networking, hostfs, UBD and the
management console are disabled. Only the result, or a failing source line
and errno, is reported. The runner also checks the guest console for kernel
faults and selected synthetic names and paths; this is not a general log
privacy audit.

## Coverage and limits

- The guest creates configfs mappings without logging application names.
  It checks case collisions, numeric bounds, embedded NULs, creator-only
  writes (apart from privileged override) and recreation with an old fd open.
- The first two mounts use `local_dst,user_id,ra_pages,cache_dir,cloud_dir,merge`
  in storage-service order. The third uses `cloud_disk` instead of the last
  two options. Tests cover the device, combined and local documents binds,
  a simultaneous ShareFS root and a synthetic ShareFS subdirectory bind.
- A bad cache, a missing lower directory and duplicate control registration
  fail at different points. A failed attempt must not leave a stale `cmd`
  node or remove a working one. Three cycles check the path hash, teardown,
  application and account separation, and ownership of **new** files after
  changing a mapping. Existing files are not relabelled by this test.
- After unmounting HMDFS, the guest unmounts and remounts the lower filesystem
  and checks the contents, owner and `user.hmdfs.perm` values (`0x0153` for
  the app directory, `0x01b4` for a file). This is not a power-loss test.

For an ARM64 compile check only, use `prepare.sh board "$OH41" NEW_DIRECTORY`.
In a separate disposable copy of the board sources, use that output as the
entire `fs/hmdfs` directory, not an overlay on the Android implementation.
The board already has the Kconfig and Makefile entries. Only in that copy's
`arch/arm64/configs/ohos-trial.config`, require `HMDFS_FS`, `HMDFS_FS_PERMISSION` and
`HMDFS_FS_ENCRYPTION` built in and `HMDFS_FS_DEBUG` off. Check that TLS,
configfs, `HW_F2FS_FS` and `F2FS_FS_XATTR` are built in. Build `ohos-trial`
and check the output using `scripts/next_preflight.py --out` from the main
repository. A matching option table is not permission to flash.

Neither UML nor the compile check runs the device's `hw_f2fs`, encrypted
data volume, real storage daemon, SELinux domains, cloud backend or remote
peers. In particular this does not establish TLS interoperability, the
service's ability to create mappings under policy, or a fix for boot delay.
