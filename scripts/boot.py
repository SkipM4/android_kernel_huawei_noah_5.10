#!/usr/bin/env python3
"""Repack the NOH 4.2.0.196 boot partition with the built-in modem kernel."""
import argparse
import gzip
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
STOCK = ROOT / 'images/backup/NOH-104.2.0.196/boot.img'
OUT = ROOT / 'out/builtin'
KEY = ROOT / 'keys/NOH-test-boot.pem'
KERNEL_MAKEFILE = ROOT / 'Code_Opensource/kernel/Makefile'


def kernel_version():
    values = {}
    for line in KERNEL_MAKEFILE.read_text().splitlines():
        match = re.match(r'^(VERSION|PATCHLEVEL|SUBLEVEL)\s*=\s*(\d+)', line)
        if match:
            values[match.group(1)] = match.group(2)
    try:
        return '.'.join(values[name] for name in ('VERSION', 'PATCHLEVEL', 'SUBLEVEL'))
    except KeyError as exc:
        raise SystemExit(f'Missing kernel version field: {exc.args[0]}')


def unpack(image, dest):
    args = subprocess.check_output(['unpack_bootimg', '--boot_img', image, '--out', dest,
                                    '--format=mkbootimg', '-0']).decode().split('\0')
    return dict(zip(args[:-1:2], args[1::2], strict=True))


def repack(args, path):
    subprocess.run(['mkbootimg', *(item for pair in args.items() for item in pair),
                    '--output', path], check=True)


def properties(image):
    info = subprocess.check_output(['avbtool', 'info_image', '--image', image], text=True)
    return re.findall(r"^ +Prop: (\S+) -> '(.*)'$", info, re.M)


def verify_kernel(kernel):
    raw = gzip.decompress(kernel.read_bytes())
    if raw[56:60] != b'ARMd' or raw != kernel.with_suffix('').read_bytes():
        raise SystemExit('Image.gz does not contain the built ARM64 Image')
    # Use Kbuild's recorded identity, not the account doing the repack.
    header = (OUT / 'include/generated/compile.h').read_bytes()
    identity = dict(re.findall(rb'^#define LINUX_COMPILE_(BY|HOST) "(.+)"$', header, re.M))
    if len(identity) != 2:
        raise SystemExit('Missing Kbuild user or host in compile.h')
    expected = b'Linux version %s (%s@%s)' % (kernel_version().encode(),
                                             identity[b'BY'], identity[b'HOST'])
    if expected not in raw:
        raise SystemExit('Unexpected kernel release or build identity')
    start = raw.index(b'IKCFG_ST') + 8
    config = gzip.decompress(raw[start:raw.index(b'IKCFG_ED', start)])
    if config != (OUT / '.config').read_bytes():
        raise SystemExit('Embedded kernel config differs from the build')
    subprocess.run(['python3', ROOT / 'scripts/modules.py', 'check', '--profile', 'builtin'],
                   check=True)


def package(work, version):
    subprocess.run(['avbtool', 'verify_image', '--image', STOCK], check=True)
    stock = STOCK.read_bytes()
    if len(stock) != 30 * 1024 * 1024 or struct.unpack_from('<II', stock, 36) != (2048, 2):
        raise SystemExit('Expected a 30 MiB header v2 boot image with 2048-byte pages')
    payload_size, = struct.unpack_from('>Q', stock, len(stock) - 52)
    args = unpack(STOCK, work / 'original')
    image = work / 'boot.img'
    repack(args, image)
    if image.read_bytes() != stock[:payload_size]:
        raise SystemExit('Stock boot payload changed during repack')
    print('Stock boot payload reproduced byte for byte')
    if not version:
        return

    target = ROOT / f'images/test/NOH-{kernel_version()}-builtin-{version}-boot.img'
    target.parent.mkdir(parents=True, exist_ok=True)
    kernel = OUT / 'arch/arm64/boot/Image.gz'
    verify_kernel(kernel)
    args['--kernel'] = str(kernel)
    repack(args, image)
    props = properties(STOCK)
    if len(props) != 2:
        raise SystemExit('Unexpected stock AVB properties')
    KEY.parent.mkdir(mode=0o700, exist_ok=True)
    if not KEY.exists():
        with KEY.open('xb') as key:
            subprocess.run(['openssl', 'genrsa', '2048'], stdout=key, check=True)
    subprocess.run(['avbtool', 'add_hash_footer', '--image', image, '--partition_name', 'boot',
                    '--partition_size', str(len(stock)), '--hash_algorithm', 'sha256',
                    '--algorithm', 'SHA256_RSA2048', '--key', KEY,
                    *(arg for k, v in props for arg in ('--prop', f'{k}:{v}'))], check=True)
    subprocess.run(['avbtool', 'verify_image', '--image', image, '--key', KEY], check=True)
    if image.stat().st_size != len(stock) or properties(image) != props:
        raise SystemExit('Partition size or boot AVB properties changed')
    extracted = unpack(image, work / 'test')
    for component in ('--kernel', '--ramdisk', '--dtb'):
        if Path(extracted.pop(component)).read_bytes() != Path(args.pop(component)).read_bytes():
            raise SystemExit(f'Unexpected {component} content')
    if extracted != args:
        raise SystemExit('Boot arguments changed')
    # Publish only a verified image, without overwriting an earlier test version.
    target.hardlink_to(image)
    print(target.relative_to(ROOT))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--check-stock', action='store_true')
    mode.add_argument('--version', metavar='v001')
    args = parser.parse_args()
    if args.version and not re.fullmatch(r'v[0-9]{3,}', args.version):
        parser.error('Use a version such as v001')
    os.umask(0o077)
    tmp = ROOT / '.tmp'
    tmp.mkdir(exist_ok=True)
    os.environ['TMPDIR'] = str(tmp)
    with tempfile.TemporaryDirectory(dir=tmp) as directory:
        package(Path(directory), args.version)


if __name__ == '__main__':
    main()
