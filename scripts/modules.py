#!/usr/bin/env python3
"""Verify the two shipping modules against the original kernel and a new build."""
import argparse
import gzip
from pathlib import Path
import re
import struct
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
STOCK = ROOT / 'images/backup/NOH-104.2.0.196'
MODULES = ('balong_modem.ko', 'hisi_dummy_ko.ko')
MARKER = b'~Module signature appended~\n'


def stock_certificate():
    boot = (STOCK / 'boot.img').read_bytes()
    size = struct.unpack_from('<I', boot, 8)[0]
    page = struct.unpack_from('<I', boot, 36)[0]
    kernel = gzip.decompress(boot[page:page + size])
    # The stock build contains one distinct DER X.509 v3 certificate.
    certs = set()
    for match in re.finditer(rb'\x30\x82..\x30\x82..\xa0\x03\x02\x01\x02', kernel, re.S):
        start = match.start()
        length = 4 + int.from_bytes(kernel[start + 2:start + 4], 'big')
        der = kernel[start:start + length]
        result = subprocess.run(['openssl', 'x509', '-inform', 'DER'],
                                input=der, capture_output=True)
        if result.returncode == 0:
            certs.add((der, result.stdout))
    if len(certs) != 1:
        raise SystemExit(f'Expected one stock signing certificate, found {len(certs)}')
    return certs.pop()


def verify_module(path, cert, tmp):
    data = path.read_bytes()
    if not data.endswith(MARKER):
        raise SystemExit(f'{path.name} is unsigned')
    # struct module_signature precedes the marker and follows the detached CMS.
    end = len(data) - len(MARKER) - 12
    length = struct.unpack_from('>I', data, end + 8)[0]
    payload = tmp / 'payload'
    payload.write_bytes(data[:end - length])
    subprocess.run(['openssl', 'cms', '-verify', '-binary', '-inform', 'DER',
                    '-nointern', '-noverify', '-certfile', cert, '-content', payload],
                   input=data[end - length:end], stdout=subprocess.DEVNULL, check=True)


def vermagic(path):
    return subprocess.check_output(['modinfo', '-F', 'vermagic', path], text=True).strip()


def check_certificate(out, der):
    if (out / 'certs/signing_key.x509').read_bytes() != der:
        raise SystemExit('Kernel certificate differs from the verified stock signer')
    kernel = gzip.decompress((out / 'arch/arm64/boot/Image.gz').read_bytes())
    if der not in kernel:
        raise SystemExit('Stock signer absent from Image.gz')


def check_abi(out):
    exports = {}
    for row in (out / 'Module.symvers').read_text().splitlines():
        crc, name, owner, *_ = row.split()
        if owner == 'vmlinux':
            exports[name] = int(crc, 16)
    errors = []
    for name in MODULES:
        path = STOCK / name
        built, = out.rglob(name)
        if vermagic(path) != vermagic(built):
            errors.append(f'{name} vermagic: {vermagic(path)} != {vermagic(built)}')
        rows = subprocess.check_output(['modprobe', '--show-modversions', path],
                                       text=True).splitlines()
        if not rows:
            raise SystemExit(f'{name} has no versioned symbols')
        mismatches = missing = 0
        for row in rows:
            crc, symbol = row.split()
            if symbol not in exports:
                missing += 1
                errors.append(f'{name} {symbol} missing')
            elif int(crc, 16) != exports[symbol]:
                mismatches += 1
                errors.append(f'{name} {symbol} {crc} != 0x{exports[symbol]:08x}')
        print(f'{name}: {len(rows)} versioned imports, {missing} missing, {mismatches} CRC differences')
    if errors:
        report = out / 'module-abi.txt'
        report.write_text('\n'.join(errors) + '\n')
        raise SystemExit(f'Module ABI check failed, see {report}')
    (out / 'module-abi.txt').unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('prepare', 'check'))
    parser.add_argument('--profile', choices=('device', 'builtin'), default='device')
    args = parser.parse_args()
    out = ROOT / 'out' / args.profile
    der, pem = stock_certificate()
    with tempfile.TemporaryDirectory(dir=ROOT / '.tmp') as work:
        tmp = Path(work)
        cert = tmp / 'signer.pem'
        cert.write_bytes(pem)
        for name in MODULES:
            verify_module(STOCK / name, cert, tmp)
    if args.action == 'prepare':
        cert = out / 'certs/noah-stock.pem'
        cert.parent.mkdir(parents=True, exist_ok=True)
        cert.write_bytes(pem)
    else:
        check_certificate(out, der)
        if args.profile == 'device':
            check_abi(out)


if __name__ == '__main__':
    main()
