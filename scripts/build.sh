#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
src=$root/Code_Opensource/kernel
case ${1:-} in
    nolto|builtin) jobs=8 ;;
    device) jobs=4 ;;
    *) echo "Usage: $0 {nolto|builtin|device} [config|build|make-target ...]" >&2; exit 2 ;;
esac
profile=$1
shift
out=$root/out/$profile
export TMPDIR=$root/.tmp
mkdir -p "$out" "$TMPDIR"
clang=${NOAH_CLANG:-/home/data/Allen/tools/toolchains/clang-r416183b1}
export PATH="$clang/bin:$root/tools/bin:$PATH:/home/data/Allen/tools/host/bin"
export KBUILD_BUILD_USER=Noah KBUILD_BUILD_HOST="$profile"
export LOCALVERSION= LC_ALL=C
log=$TMPDIR/$profile.log
exec 3>&2 >"$log" 2>&1
trap 's=$?; if ((s)); then tail -20 "$log" >&3; fi; exit "$s"' EXIT
make_kernel() {
    make -C "$src" O="$out" ARCH=arm64 LLVM=1 LLVM_IAS=1 \
        CLANG_PREBUILTS_PATH="${clang%/}/" CROSS_COMPILE=aarch64-linux-gnu- \
        CROSS_COMPILE_COMPAT=arm-linux-gnueabi- -j"${JOBS:-$jobs}" "$@"
}
configure() {
    local fragments=("$root/configs/common.config")
    if [[ $profile == builtin ]]; then
        fragments+=("$root/configs/nolto.config")
    fi
    if [[ $profile != nolto ]]; then
        python3 "$root/scripts/modules.py" prepare --profile "$profile"
        fragments+=("$root/configs/signed.config")
    fi
    fragments+=("$root/configs/$profile.config")
    make_kernel merge_baltimore_defconfig
    (cd "$out" && "$src/scripts/kconfig/merge_config.sh" -m .config "${fragments[@]}")
    make_kernel olddefconfig
    while IFS= read -r setting; do
        if ! grep -Fxq "$setting" "$out/.config"; then
            echo "Unmet setting: $setting"; return 1
        fi
    done < <(grep -hE '^(CONFIG_|# CONFIG_)' "${fragments[@]}")
}
case ${1:-build} in
    config) configure ;;
    build) configure; make_kernel Image.gz modules ;;
    *) make_kernel "$@" ;;
esac
