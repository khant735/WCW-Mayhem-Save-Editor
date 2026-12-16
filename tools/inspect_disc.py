"""Read-only root ISO9660 and recursive BIGF inventory for Mayhem MODE2/2352."""
import argparse
import csv
import hashlib
import struct
from pathlib import Path


class Disc:
    def __init__(self, stream, size):
        if size % 2352:
            raise ValueError("not a whole number of raw sectors")
        self.stream, self.sectors = stream, size // 2352

    def sector(self, lba):
        if not 0 <= lba < self.sectors:
            raise ValueError("LBA outside image")
        self.stream.seek(lba * 2352)
        raw = self.stream.read(2352)
        if len(raw) != 2352 or raw[:12] != b"\0" + b"\xff" * 10 + b"\0" or raw[15] != 2:
            raise ValueError(f"invalid Mode 2 sector {lba}")
        if raw[16:20] != raw[20:24] or raw[18] & 0x20:
            raise ValueError(f"not Mode 2 Form 1 at {lba}")
        return raw[24:2072]

    def read(self, lba, length):
        if length < 0 or lba + (length + 2047)//2048 > self.sectors:
            raise ValueError("extent outside image")
        return b"".join(self.sector(lba+i) for i in range((length+2047)//2048))[:length]

    def root(self):
        pvd = self.sector(16)
        if pvd[:7] != b"\x01CD001\x01":
            raise ValueError("expected primary volume descriptor at 16")
        def both(data, offset):
            little, big = struct.unpack_from("<I", data, offset)[0], struct.unpack_from(">I", data, offset+4)[0]
            if little != big:
                raise ValueError("ISO9660 endian mismatch")
            return little
        if both(pvd, 80) != self.sectors or pvd[128:132] != b"\x00\x08\x08\x00":
            raise ValueError("unexpected volume geometry")
        root = pvd[156:190]
        records = self.read(both(root,2),both(root,10))
        pos = 0
        while pos < len(records):
            n = records[pos]
            if not n:
                pos = (pos//2048+1)*2048
                continue
            r = records[pos:pos+n]
            if len(r) != n or n < 34 or 33+r[32] > n:
                raise ValueError("invalid directory record")
            pos += n
            if r[25] & 2:
                continue
            if r[25] & 0x80 or r[26:28] != b"\0\0":
                raise ValueError("unsupported multi-extent or interleaved file")
            name = r[33:33+r[32]].decode("ascii").split(";")[0]
            yield name, both(r,2), both(r,10)


def big_entries(data):
    if len(data) < 16 or data[:4] != b"BIGF":
        raise ValueError("not BIGF")
    total, count, end = struct.unpack_from(">III", data, 4)
    if total > len(data) or total < end or end < 16 or count > (end-16)//9:
        raise ValueError("invalid BIGF header")
    pos = 16
    for _ in range(count):
        if pos+9 > end:
            raise ValueError("truncated BIGF entry")
        offset, size = struct.unpack_from(">II",data,pos)
        stop = data.find(b"\0",pos+8,end)
        if stop < 0 or offset < end or offset+size > len(data):
            raise ValueError("invalid BIGF member")
        name = data[pos+8:stop].decode("ascii")
        pos = stop+1
        yield name, offset, size



def rebuild_big(entries):
    """Build the observed Mayhem BIGF variant (unpadded size, aligned member offsets)."""
    names = [name.encode("ascii") + b"\0" for name, _ in entries]
    end = 16 + sum(8 + len(name) for name in names)
    logical_size = end + sum(len(member) for _, member in entries)
    header = bytearray(b"BIGF" + struct.pack(">III", logical_size, len(entries), end))
    payload = bytearray()
    for name, (_, member) in zip(names, entries):
        padding = (-(end + len(payload))) % 8
        payload.extend(b"\0" * padding)
        header.extend(struct.pack(">II", end + len(payload), len(member)) + name)
        payload.extend(member)
    return bytes(header + payload)


def shpp_entries(data):
    """Read SHPP directory only, not image or palette payloads."""
    if len(data) < 16 or data[:4] != b"SHPP":
        raise ValueError("not SHPP")
    size, count = struct.unpack_from("<II", data, 4)
    if size != len(data) or count > (size - 16)//8:
        raise ValueError("bad SHPP header")
    for i in range(count):
        pos = 16 + i*8
        name = data[pos:pos+4].decode("ascii")
        offset = struct.unpack_from("<I", data, pos+4)[0]
        if not 16 + count*8 <= offset < size:
            raise ValueError("bad SHPP entry offset")
        yield name, offset


def classify(data):
    if data[:4] == b"BIGF":
        return "BIGF"
    if data[:4] in (b"SHPP", b"SHPS", b"SHPI", b"SHPM"):
        return data[:4].decode()
    if data[:4] == b"\x10\0\0\0":
        return "possible TIM"
    if len(data) >= 2 and data[1] == 0xfb and data[0] in (0x10,0x90):
        return "possible RefPack"
    return "unclassified"


def walk(data, path, depth=0):
    if depth > 16:
        raise ValueError("archive nesting limit")
    for name, offset, size in big_entries(data):
        member = data[offset:offset+size]
        full = path + "/" + name
        kind = classify(member)
        yield full, offset, size, kind, member[:8].hex(), hashlib.sha256(member).hexdigest()
        if kind == "BIGF":
            yield from walk(member,full,depth+1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bin",type=Path)
    parser.add_argument("--out",type=Path,required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    with args.bin.open("rb") as stream:
        disc = Disc(stream,args.bin.stat().st_size)
        root = sorted(disc.root(),key=lambda e:e[1])
        with (args.out/"root.csv").open("w",newline="") as f:
            writer = csv.writer(f)
            writer.writerow(("filename","lba","exact_iso_bytes"))
            writer.writerows(root)
        with (args.out/"members.csv").open("w",newline="") as f, (args.out/"shpp.csv").open("w",newline="") as sf:
            writer = csv.writer(f)
            writer.writerow(("path","parent_offset","size","signature","first8_hex","sha256"))
            sw = csv.writer(sf)
            sw.writerow(("archive","member","entry","tag","offset"))
            for name,lba,size in root:
                if name.endswith(".BIG") and name not in ("ZSOUND.BIG","ZZMUSIC.BIG","ZZSPEECH.BIG"):
                    data = disc.read(lba,size)
                    if data[:4] != b"BIGF":
                        print(name, "unsupported root signature", data[:8].hex())
                        continue
                    entries = list(big_entries(data))
                    rebuilt = rebuild_big([(n, data[o:o+s]) for n,o,s in entries])
                    if rebuilt != data:
                        raise ValueError(f"{name}: BIGF reconstruction mismatch")
                    print(name, "round trip PASS")
                    for member, offset, size in entries:
                        payload = data[offset:offset+size]
                        if payload[:4] == b"SHPP":
                            sw.writerows((name,member,i,tag,off) for i,(tag,off) in enumerate(shpp_entries(payload)))
                    rows = list(walk(data,name))
                    writer.writerows(rows)
                    print(name,len(list(big_entries(data))),"direct,",len(rows),"recursive members")


if __name__ == "__main__":
    main()
