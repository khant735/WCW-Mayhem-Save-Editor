# Native CAW geometry selector and retail working CLUTs — 2026-12-24

The CAW appearance is not a separate P3O for each named preset. Both original
MOTEX archives contain 21 complete CAW family meshes: three bodies with seven
geometry variants each. The game selects a complete mesh, then composes its
indexed textures. The numbered suffixes are hair geometry, not preset IDs.

## Native selector

Retail SLUS_009.63 SHA-256:
`967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a`.
July prototype PSX.EXE SHA-256:
`e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a`.

| Revision | Selector function | Table RAM | Table file offset | CAW record base |
|---|---|---|---|---|
| Retail | 0x800241F0 | 0x8008AC80 | 0x7B480 | 0x8009A7A8 |
| Prototype | 0x80027C58 | 0x8008F094 | 0x7F894 | 0x8009E240 |

Both functions compute record address (index & 255) * 216 + base, read byte
+0x48 (hair) and +0x44 (body), then return the low byte of the table entry
at table + 32 * body + 4 * hair. The 24 little-endian words are identical.
Retail FLUFF menu parameter 2 provides SMALL/LARGE/POWERFUL; parameter 6
provides the eight hair labels below. Prototype selector arithmetic and
table contents match; its menu text has not been independently traced here.
All 21 distinct slots resolve through the supplied FILESYS.BIG LINKINFO.PLN
to the listed meshes and **AT_psx.ptl**. The supplied LINKINFO is one
revision's original table; model names and material groups were checked
independently in both original MOTEX archives.

| Hair selector | Geometry suffix | Small (LU) slot | Large (AT) slot | Powerful (PO) slot | Vertices (all families, both revisions) |
|---|---|---:|---:|---:|---:|
| Bald (0) | base | 30 | 44 | 37 | 357 |
| Close-shaven (1) | base | 30 | 44 | 37 | 357 |
| Short hair (2) | 1 | 29 | 43 | 36 | 363 |
| Flat top (3) | 2 | 28 | 42 | 35 | 363 |
| Long hair (4) | 3 | 27 | 41 | 34 | 348 |
| Mohawk (5) | 4 | 26 | 40 | 33 | 384 |
| Ponytail (6) | 5 | 25 | 39 | 32 | 375 |
| Afro (7) | 6 | 24 | 38 | 31 | 351 |

The base geometries have ten material names; variants 1–6 add cw_hair.
All 42 meshes (21 per revision) decoded successfully and contain precisely
the expected ten or eleven names, regardless of order. Retail compositor
group index order:

| Group | Material |
|---:|---|
| 0 | cw_head1 |
| 1 | cw_hair |
| 2 | cw_chest1 |
| 3 | cw_back1 |
| 4 | cw_armul |
| 5 | cw_armur |
| 6 | cw_armdl |
| 7 | cw_armdr |
| 8 | cw_legf1 |
| 9 | cw_legb1 |
| 10 | cw_boot1 |

AT_psx.ptl, LU_psx.ptl and PO_psx.ptl are byte-identical within each
revision. Equal vertex counts do not imply equal geometry; the families
have different vertex-region hashes. The browser now labels the existing
body/hair source meshes and groups them by native body family.

## Indexed texture composition and working palettes

Retail 0x80056A50 selects layers by material group and layer index.
0x80056BE4–0x80056C54 checks the skin package for the first layer, falling
back to the group directory. 0x800569D4 decodes the compressed source to a
working indexed buffer. 0x800564F4 replaces destination indices with
source indices except source index 1; 0x80056470 replaces only where both
indices differ from 1. These are index-space operations, not RGBA alpha
blending. The exact layer-specific operation dispatch and transforms are
still under investigation. The compositor uploads the indexed image
and active CLUT at 0x80057164–0x80057214.

Retail 0x80057258 reads all.pal (3584 bytes) and constructs working
palettes: palette 0 is copied unchanged; for palettes 1–6 it copies
palette 0 then copies **bytes 4–67 inclusive** from the corresponding
raw block (32 RGB555/STP words, indices 2–33). Other words retain palette
0. The raw blocks are not equivalent to these working CLUTs. In the
original retail file the number of different bytes outside the copied
range, compared with block 0, is 432 for blocks 1–5 and 443 for block 6.
The prototype's native loader at 0x8005A0C8 (format string
`%spal%d.tim` at 0x80013B50) loads seven separate TIMs, i=0..6.
0x8005A15C–0x8005A168 copies the first 512-byte CLUT. For i>0,
0x8005A174–0x8005A180 copies base palette 0; 0x8005A184–0x8005A220
copies source bytes 4..67 into the destination. Thus both revisions
use the same palette construction with different source packaging.
The original retail and prototype CAW_PSX.BIG yield byte-identical
working CLUTs in all seven cases. A native masked-copy routine
(retail 0x80056470) also matches prototype 0x8005924C byte-for-byte.

The browser now offers "Native working CLUT" previews on the two audited
CAW_PSX.BIG archives (retail CRC32 DBC10D70, prototype CRC32 4F4D5F28).
Raw palette inspection and exports remain unchanged. This is a palette
preview, not an assertion that a particular texture uses a particular
working palette. The other prototype CAW.BIG retains raw preview only:
the native loader references CAW_PSX.BIG.

## Remaining work at the time of this checkpoint

**Follow-up:** [composed CAW previews](2026-12-24-caw-composed-previews.md) now implements all twelve fixed recipes and documents the native palette pointer offset. The limitations below describe the earlier checkpoint.

The geometry selector and material names are verified but the full
preset-specific composition operations (mirroring, masks, dimensions,
palette selection and upload coordinates) still need tracing. In
particular, REF's 21 ordered source references are not 21 independent
meshes, and a preset does not imply a fixed body/hair geometry. No
placeholder is promoted to REF or any other named template. The thirteen
named template choices remain unavailable as assembled wrestlers;
all ordinary scene slots and current animation paths are unchanged.

## Reproduction

`MayhemCawModelTest` runs synthetic selector, material and palette tests
without commercial data. With user-owned files it additionally verifies
both tables, the link names and all 42 full mesh material sets. Optional
CAW_PSX archives verify the seven derived palettes against each other:

```sh
MayhemCawModelTest SLUS_009.63 PSX.EXE FILESYS.BIG retail-MOTEX.BIG prototype-MOTEX.BIG retail-CAW_PSX.BIG prototype-CAW_PSX.BIG
```

No original assets, executable dumps, or composed texture images are
distributed.
