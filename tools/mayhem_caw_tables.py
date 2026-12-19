#!/usr/bin/env python3
"""Inspect USA retail CAW metadata from the user's own PS-X EXE and FLUFF.OVR.

Read-only; emits JSON to stdout. No binaries, textures or translated code are
embedded. This is a static table inspector, not a game runtime or save editor.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

SLUS_SHA = '967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a'
FLUFF_SHA = 'd62f63b1fca2f5e46a0a3f9d9864c709e423fd18b78da9449c2a318cd9e0a426'
GROUPS = ('cw_head1', 'cw_hair', 'cw_chest1', 'cw_back1', 'cw_armul',
          'cw_armur', 'cw_armdl', 'cw_armdr', 'cw_legf1', 'cw_legb1', 'cw_boot1')
ARCHIVES = ('heads.psh', 'heads.psh', 'chests.psh', 'backs.psh',
            'arms.psh', 'arms.psh', 'arms.psh', 'arms.psh', 'legs.psh', 'legs.psh', 'boots.psh')
GROUP_TABLE = 0x8008CD34
PRESET_TABLE = 0x8008CF6C
PRESET_COUNT = 13  # boundary at 0x8008CFD4, corroborated by FLUFF menu count
MENU_FILE_OFFSET = 0x34718
MENU_COUNT = 60
FLUFF_BASE = 0x800B08E0


class Image:
    def __init__(self, data, base):
        self.data, self.base = data, base

    def read(self, address, size):
        offset = address - self.base
        if offset < 0 or size < 0 or offset + size > len(self.data):
            raise ValueError(f'out-of-image address {address:#010x}, size {size}')
        return self.data[offset:offset + size]

    def u32(self, address):
        return struct.unpack('<I', self.read(address, 4))[0]

    def cstring(self, address):
        offset = address - self.base
        self.read(address, 1)
        end = self.data.find(b'\0', offset, min(len(self.data), offset + 256))
        if end < 0:
            raise ValueError(f'unterminated menu string at {address:#010x}')
        return self.data[offset:end].decode('ascii', errors='strict')


def exe_image(data):
    if len(data) < 0x800 or data[:8] != b'PS-X EXE':
        raise ValueError('not a PS-X EXE')
    base, size = struct.unpack_from('<II', data, 0x18)
    if base != 0x80010000 or size <= 0 or size > len(data) - 0x800:
        raise ValueError('unexpected PS-X EXE image range')
    return Image(data[0x800:0x800 + size], base)


def inspect_groups(main):
    groups = []
    save_offset = 0x70
    for group, (name, archive) in enumerate(zip(GROUPS, ARCHIVES)):
        descriptor = main.u32(GROUP_TABLE + group * 4)
        count = main.u32(descriptor)
        rows = main.u32(descriptor + 4)
        if not 1 <= count <= 103 or save_offset + count > 0xD7:
            raise ValueError(f'invalid layer count for group {group}: {count}')
        raw = main.read(rows, count * 5)
        layers = []
        for layer in range(count):
            entry = raw[5 * layer:5 * layer + 5]
            layers.append(dict(layer=layer, save_record_offset=save_offset,
                               initial_selector=entry[0], prefix_raw_hex=entry[1:].hex(),
                               prefix=entry[1:].split(b'\0', 1)[0].decode('ascii', errors='backslashreplace')))
            save_offset += 1
        groups.append(dict(group=group, component=name, archive=archive,
                           descriptor=hex(descriptor), layers=layers))
    if save_offset != 0xD7:
        raise ValueError(f'expected 103 layer records, got {save_offset - 0x70}')
    return groups


def inspect_presets(main):
    presets = []
    for index in range(PRESET_COUNT):
        row = PRESET_TABLE + index * 8
        base_selector = struct.unpack('b', main.read(row, 1))[0]
        pair_pointer = main.u32(row + 4)
        pairs = []
        if pair_pointer:
            for n in range(256):
                param = main.read(pair_pointer + n * 2, 1)[0]
                if param == 0xFF:
                    break
                if param >= 60:
                    raise ValueError(f'invalid preset {index} parameter {param}')
                value = struct.unpack('b', main.read(pair_pointer + n * 2 + 1, 1))[0]
                pairs.append(dict(parameter=param, signed_value=value, raw_value=value & 0xFF))
            else:
                raise ValueError(f'no sentinel in preset {index}')
        presets.append(dict(index=index, initial_base_selector=base_selector,
                            pair_pointer=hex(pair_pointer), overrides=pairs))
    return presets


def inspect_menus(fluff):
    # Establish descriptor field order from the independently known template row.
    row = FLUFF_BASE + MENU_FILE_OFFSET + 3 * 8
    a, b = struct.unpack('<II', fluff.read(row, 8))
    known = FLUFF_BASE + 0x33E90
    if (a, b) == (13, known):
        count_first = True
    elif (a, b) == (known, 13):
        count_first = False
    else:
        raise ValueError('template menu descriptor does not match research checkpoint')
    tables = []
    for index in range(MENU_COUNT):
        row = FLUFF_BASE + MENU_FILE_OFFSET + index * 8
        a, b = struct.unpack('<II', fluff.read(row, 8))
        count, ptr = (a, b) if count_first else (b, a)
        if count > 599:
            raise ValueError(f'invalid menu count {count} at table {index}')
        if count:
            fluff.read(ptr, count * 4)
        labels = []
        for n in range(count):
            address = fluff.u32(ptr + n * 4)
            labels.append(dict(index=n, address=hex(address),
                               name=fluff.cstring(address) if address else None))
        tables.append(dict(index=index, pointer=hex(ptr), labels=labels))
    if sum(len(t['labels']) for t in tables) != 599 or sum(bool(t['labels']) for t in tables) != 42:
        raise ValueError('CAW menu entry count differs from the recorded 599')
    return tables


def inspect_head_choices(main):
    """Read the seven base-dependent head-name tables (param 5)."""
    out = []
    for base in range(7):
        ptr = main.u32(0x8008CEC8 + base * 4)
        entries = []
        for index in range(26):
            p = main.u32(ptr + index * 8)
            if not p:
                break
            name = main.cstring(p)
            if not name:
                break
            entries.append(dict(index=index, name=name, selector=main.u32(ptr + index * 8 + 4)))
        out.append(dict(base=base, pointer=hex(ptr), labels=entries))
    return out


def inspect(main, fluff):
    groups = inspect_groups(main)
    presets = inspect_presets(main)
    menus = inspect_menus(fluff)
    heads = inspect_head_choices(main)
    # Parameter 3 is the preset dispatcher; FLUFF indexes descriptors by parameter ID.
    for preset, label in zip(presets, menus[3]['labels']):
        preset['menu_name'] = label['name']
        for pair in preset['overrides']:
            labels = menus[pair['parameter']]['labels']
            if pair['parameter'] == 5:
                base = preset['initial_base_selector']
                labels = heads[base if 0 <= base < 6 else 0]['labels']
            if 0 <= pair['signed_value'] < len(labels):
                pair['menu_name'] = labels[pair['signed_value']]['name']
    return dict(status='verified USA retail static menu and preset metadata',
                groups=groups, presets=presets, menus=menus, dynamic_head_lists=heads)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('slus', type=Path)
    p.add_argument('fluff', type=Path)
    args = p.parse_args()
    try:
        exe, overlay = args.slus.read_bytes(), args.fluff.read_bytes()
        if hashlib.sha256(exe).hexdigest() != SLUS_SHA or hashlib.sha256(overlay).hexdigest() != FLUFF_SHA:
            raise ValueError('input hashes do not match the documented USA retail revision')
        result = inspect(exe_image(exe), Image(overlay, FLUFF_BASE))
    except (OSError, ValueError, struct.error) as e:
        p.exit(2, f'CAW inspection stopped: {e}\n')
    print(json.dumps(result, indent=2, ensure_ascii=True))


if __name__ == '__main__':
    main()
