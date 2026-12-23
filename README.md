# Noah kernel for Huawei Mate 40 Pro

This is the Kirin 9000 NOH-AN00/NOH-AN01 vendor kernel, based on Huawei's
HarmonyOS 3.0 5.10.43 sources with selected Linux stable changes through
5.10.276. It is not a complete upstream merge or a GKI-compatible kernel.
The modem and dummy driver are built in; do not load the stock modules.
See `COPYING` and `LICENSES/` for licensing terms.

## Build from source

Use an absolute path to Android Clang r416183b1 (LLVM 12). Host tools include
GNU make, flex, bison, bc, Perl, Python 3.10+, OpenSSL and the ELF development
headers. The device configuration is `arch/arm64/configs/noah_defconfig`.

```sh
export NOAH_CLANG=/path/to/clang-r416183b1
scripts/build.sh nolto build
```

This profile uses the normal Kbuild-generated signing certificate, without
phone files. It produces `out/nolto/arch/arm64/boot/Image.gz`, not a flashable
boot image. Run `scripts/build.sh nolto config` for configuration only.
Build logs are under `.tmp/`. Set `JOBS` to adjust parallelism.

## Device build

For HarmonyOS 4.2.0.196, place your matching `boot.img`, `balong_modem.ko`
and `hisi_dummy_ko.ko` in `images/backup/NOH-104.2.0.196/`. The `builtin`
profile checks both module signatures and uses the public signer extracted
from the stock boot image. This does not establish stock module ABI parity.
Repacking also requires `unpack_bootimg`, `mkbootimg` and `avbtool` on PATH.

```sh
scripts/build.sh builtin build
python3 scripts/boot.py --version v173
```

The packer verifies the stock payload and writes a test image under
`images/test/`. It uses `keys/NOH-test-boot.pem`, generating a local test key
if absent. This is not a factory signature. Use only on the matching unlocked
device with a verified rollback image. The ramdisk is a separate partition.
No stock image, module, signing key or local test history is distributed.

## SELinux

SELinux defaults to enforcing. The packaging script preserves the stock
command line. With `CONFIG_SECURITY_SELINUX_DEVELOP=y`, an authorized root
domain can request permissive mode with `setenforce 0` and restore enforcing
mode with `setenforce 1`. An explicit `enforcing=0` on the kernel command
line selects permissive mode at kernel startup; Android init may subsequently
restore enforcing mode. `CONFIG_SECURITY_SELINUX_BOOTPARAM` controls the
separate `selinux=` switch and is not enabled. Both Huawei root-check
options are disabled.
