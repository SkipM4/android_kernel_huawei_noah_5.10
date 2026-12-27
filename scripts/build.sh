#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
src=$root
case ${1:-} in
    nolto|builtin|ohos|ohos-trial) jobs=8 ;;
    device) jobs=4 ;;
    *) echo "Usage: $0 {nolto|builtin|device|ohos|ohos-trial} [config|build|make-target ...]" >&2; exit 2 ;;
esac
profile=$1
shift
out=$root/out/$profile
export TMPDIR=$root/.tmp
mkdir -p "$out" "$TMPDIR"
clang=${NOAH_CLANG:-$(dirname "$(dirname "$(command -v clang)")")}
export PATH="$clang/bin:$root/tools/bin:$PATH"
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
    local config_dir="$root/arch/arm64/configs"
    local fragments=("$config_dir/common.config")
    if [[ $profile == builtin || $profile == ohos || $profile == ohos-trial ]]; then
        fragments+=("$config_dir/nolto.config")
    fi
    if [[ $profile == builtin || $profile == device ]]; then
        python3 "$root/scripts/modules.py" prepare --profile "$profile"
        fragments+=("$config_dir/signed.config")
    fi
    if [[ $profile == ohos || $profile == ohos-trial ]]; then
        fragments+=("$config_dir/builtin.config")
    fi
    if [[ $profile == ohos-trial ]]; then
        fragments+=("$config_dir/ohos.config")
    fi
    fragments+=("$config_dir/$profile.config")
    make_kernel noah_defconfig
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
