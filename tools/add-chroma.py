#!/usr/bin/env python3
"""Add the optional Gazelle MediaCodec adapter before zipalign and signing."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
LIB = 'lib/armeabi-v7a/'
PIN = 'd50a1973606612314ef0518146c1baf5863cd9052cf4c1c067fb016c3a85cc97'


def with_adapter(blob):
    if hashlib.sha256(blob).hexdigest() != PIN:
        raise ValueError('Expected the HTTP-fixed Gazelle libvlc.so from prepare-prebuilt.py')
    # Only the private dlsym lookup table in this specific app build changes.
    names = {b'libmediandk.so': b'libftavmc.so'}
    for method in (b'configure', b'queueInputBuffer', b'delete', b'stop'):
        names[b'AMediaCodec_' + method] = b'FMediaCodec_' + method
    for name, replacement in names.items():
        key = name + b'\0'
        if blob.count(key) != 1:
            raise ValueError(f'Unexpected lookup count for {name!r}')
        blob = blob.replace(key, replacement.ljust(len(key), b'\0'))
    return blob


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--cxx', required=True, help='NDK armv7a-linux-androideabi26-clang++')
    args = parser.parse_args()
    if args.input.resolve() == args.output.resolve():
        parser.error('Choose a separate output path')
    with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(args.input) as src:
        engine = with_adapter(src.read(LIB + 'libvlc.so'))
        adapter = Path(tmp) / 'libftavmc.so'
        subprocess.run([args.cxx, '-O2', '-std=c++17', '-fPIC', '-shared', '-static-libstdc++',
                        '-Wl,-z,max-page-size=16384', '-Wl,-z,defs', '-Wl,-soname,libftavmc.so',
                        str(ROOT / 'vlc/chroma/MediaCodec.cpp'), '-lmediandk', '-o', str(adapter)],
                       check=True)
        with zipfile.ZipFile(args.output, 'w') as dst:
            for info in src.infolist():
                name = info.filename
                if name.startswith('META-INF/') and name.endswith(('.SF', '.RSA', '.DSA', '.EC', '.MF')):
                    continue
                dst.writestr(info, engine if name == LIB + 'libvlc.so' else src.read(info))
            dst.writestr(LIB + adapter.name, adapter.read_bytes())


if __name__ == '__main__':
    main()
