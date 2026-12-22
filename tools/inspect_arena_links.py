#!/usr/bin/env python3
"""Read-only USA retail arena model/texture selector audit; no game assets included."""
import argparse
import hashlib
import struct
from pathlib import Path

EXE_HASH = '967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
LINK_HASH = 'ff0af581e0bfb67b2fa562b7a54a8dd7140d5306d3757ca46000154a0048f492'
RECORDS = 192
SLOTS = 18


def string_at(data, offset):
    if not 0 <= offset < len(data):
        raise ValueError(f'invalid string offset {offset:#x}')
    end = data.find(b'\0', offset)
    if end < 0:
        raise ValueError('unterminated string')
    return data[offset:end].decode('ascii'), end + 1


def records(data):
    if len(data) < RECORDS * 12:
        raise ValueError('truncated linkinfo table')
    result = []
    for i in range(RECORDS):
        model_offset, count, texture_offset = struct.unpack_from('<III', data, i * 12)
        model, _ = string_at(data, model_offset)
        if count > len(data):
            raise ValueError(f'invalid texture count in record {i}')
        textures = []
        for _ in range(count):
            name, texture_offset = string_at(data, texture_offset)
            textures.append(name)
        result.append((model, textures))
    return result


def memory_reader(data, base):
    def read(addr, size):
        offset = addr - base
        if offset < 0 or offset + size > len(data):
            raise ValueError(f'address outside supplied image: {addr:#x}')
        return data[offset:offset + size]
    return read


def selectors(read, links):
    def word(addr):
        return struct.unpack('<I', read(addr, 4))[0]
    def half(addr):
        return struct.unpack('<H', read(addr, 2))[0]
    def named(id_):
        if id_ >= len(links):
            return f'ID {id_} (unresolved)'
        model, textures = links[id_]
        return f'{id_}: {model} [{", ".join(textures) or "no explicit PTL"}]'
    def cstring(addr):
        buf = bytearray()
        for i in range(128):
            b = read(addr + i, 1)
            if b == b'\0':
                return buf.decode('ascii')
            buf.extend(b)
        raise ValueError(f'unterminated selector string at {addr:#x}')
    table = word(0x80089B10)
    for i in range(SLOTS):
        hi = half(0x80089B14 + i * 2)
        extra = half(0x80089AE4 + i * 2)
        ptr = word(table + 4 * i) if table else 0
        texture = cstring(ptr) if ptr else '(default)'
        yield (i, texture, named(hi), named(hi - 1) if hi else '(invalid)', named(extra))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument('--exe', type=Path, help='original extracted SLUS_009.63')
    mode.add_argument('--ram', type=Path, help='raw 2 MiB PS1 RAM dump, base 0x80000000')
    p.add_argument('--linkinfo', type=Path, help='original FILESYS.BIG/linkinfo.pln (required with --exe)')
    a = p.parse_args()
    try:
        if a.exe:
            data = a.exe.read_bytes()
            if hashlib.sha256(data).hexdigest() != EXE_HASH:
                raise ValueError('not the verified USA retail executable')
            if not a.linkinfo:
                raise ValueError('--exe requires --linkinfo')
            read = memory_reader(data[0x800:], 0x80010000)
        else:
            data = a.ram.read_bytes()
            if len(data) != 0x200000:
                raise ValueError('expected raw 2 MiB RAM dump')
            read = memory_reader(data, 0x80000000)
        if a.linkinfo:
            info = a.linkinfo.read_bytes()
        else:
            base = struct.unpack('<I', read(0x800A4DA0, 4))[0]
            info = read(base, 6550)
        if hashlib.sha256(info).hexdigest() != LINK_HASH:
            raise ValueError('linkinfo does not match verified USA retail bytes')
        links = records(info)
        print('Registered arena B models:')
        for i, (model, textures) in enumerate(links):
            if model.lower().endswith('b.p3o'):
                print(f'{i}: {model} -> {", ".join(textures) or "(no explicit PTL)"}')
        print('\nArena slot | ring override | high model | low model | extra model')
        for row in selectors(read, links):
            print(' | '.join(map(str, row)))
    except (ValueError, OSError, struct.error) as exc:
        p.error(str(exc))


if __name__ == '__main__':
    main()
