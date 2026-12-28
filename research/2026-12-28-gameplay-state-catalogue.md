# 2026-12-28 — Native gameplay-state catalogue (prototype and USA retail)

**Status:** Complete state-dispatch slot inventory (94/94 in each build); state names and full transition semantics are still WIP. Read-only inspection of all four previously supplied binaries. No original data or code was modified, distributed, or patched.

**Later full-archive correction:** See the [complete PMC bank audit](2026-12-28-gameplay-state-pmc-audit.md) and its [raw state-to-motion join](state-pmc-audit/state_motion_join.csv). These supersede the selected move-family labels below and in the original CSV. State 0x49 requests RPRN, not TBKLJUM; the L2 behavioral finding remains unchanged.

## Native state namespace

The current wrestler gameplay state is a **32-bit field at wrestler +0x60** in both revisions, not a PMC animation number. The setter reads an unsigned 8-bit requested state, compares to the current state, writes the new state to +0x60 and the old value to +0x64; upon a real transition it resets signed halfword +0xC8 to -1 and clears other fields. These are independently located from the verified overlay bytes.

| Symbol (research description) | Prototype | Retail |
| --- | --- | --- |
| GAME overlay base | 0x800B4260 | 0x800B08E0 |
| State setter entry | 0x800BBD38 | 0x800B8A14 |
| State write / previous write | 0x800BBE84 / 0x800BBE88 | 0x800B8B74 / 0x800B8B78 |
| Current-state dispatcher load | 0x800C8C00 | 0x800C651C |
| Unsigned index range test | 0x800C8C08 | 0x800C6524 |
| 94-entry pointer table | 0x800B447C | 0x800B0B38 |
| Indexed dispatch transfer | 0x800C8C28 | 0x800C6544 |
| Out-of-range/default case | 0x800CD120 | 0x800CB090 |
| Common post-dispatch tail | 0x800CD12C | 0x800CB09C |
| Motion-ID request wrapper | 0x800C53EC | 0x800C2A10 |

Both dispatchers explicitly use unsigned state < 0x5E; state values 0x00–0x5D (0–93 decimal) map to 94 pointers. This does not establish every state is reachable; other dispatchers, indirect transitions and out-of-range values are possible. Both have 8 entries that route to the same default case (01, 1C, 1D, 23, 28, 34, 35, 47 hex), 5 entries that jump straight to the common tail (0C, 11, 12, 4F, 59 hex), and 81 entries that route to other cases. Prototype has 78 unique targets including the default and tail; retail has 79. State 0x0F shares 0x13's target in prototype, but retail gives 0x0F a distinct local case. A common/default target is not proof of an unused state: the downstream common code and other tasks may still act on the state.

The state setter is referenced by 158 aligned JAL words in each overlay. No aligned direct JAL/J word to the corresponding setter was found in either main executable, which does not exclude indirect calls, raw writes, aliases or other state-handling functions. Other structures use offset +0x60 too; an indiscriminate scan of LW/SW immediates is not a valid state catalogue. Main executables also supply motion lookup functions, not a second copy of this verified dispatch table.

## Priority state 0x49 (decimal 73): RPRN motion request

| Evidence | Prototype | Retail |
| --- | --- | --- |
| Direct transition requesting 0x49 | 0x800BAC08 (a1 in delay slot) | 0x800B7878 (a1 set immediately before call) |
| Case entry | 0x800CC258 | 0x800CA0E0 |
| Motion request call | 0x800CC278 | 0x800CA114 |
| Requested motion ID | 0x51 = 81 | 0x57 = 87 |
| Transition to state 0x06 | 0x800CC318 | 0x800CA1D8 |
| Alternate path through shared state 0x02 code, then 0x03 | 0x800CD0BC | 0x800CB02C |

The six-slot motion-ID shift is consistent with the previously verified [prototype PMC comparison](2026-12-23-prototype-pmc-native-verification.md). The subsequently supplied DATA.BIG archives establish that these are **RPRN** records in base_pw.pmc (prototype row 85, retail row 91), rather than TBKLJUM. See the [full audit](2026-12-28-gameplay-state-pmc-audit.md). The rendered phase and input path remain unknown. The request wrapper can substitute another motion via lookup/fallback.

The retail handler also adds orientation/entry setup before its motion request. The [prior L2 investigation](2026-12-28-prototype-retail-l2-targeting.md#6-both-gameovr-files-compared--2026-12-28) already verified the prototype state-0x49 gate allows selection when +0xC8 >= 23, whereas retail rejects this state; a synthetic original-instruction execution demonstrates a conditional target change. The dispatch trace links the state to a request for RPRN, but not to a user-observed frame or exact gameplay reachability. Do not translate +0xC8 directly into frames or seconds until its increment and timing source are traced.

**Namespace correction:** the separate retail eligibility test at 0x800BA694 reads signed halfword +0xD0 and compares 0x39; this is distinct from state +0x60 = 0x39. The state 0x39 shares a handler with 0x38, and state 0x44 requests motions 0x41 or 0x42 dynamically and can set target state 0x45. These are not established human-readable state names. The +0xD0 comparison must not be catalogued as a state restriction merely because its numeric value matches a state ID.

## Complete machine-readable catalogue

- [94-row comparative state catalogue (CSV)](2026-12-28-gameplay-state-catalogue.csv): every ID, both dispatch destinations, handler kind, local setter/motion call addresses, inferred arguments and object roles, explored-instruction counts and existing label candidates.
- [Reproducible audit tool](../tools/audit_gameplay_states.py): validates both original overlay SHA-256 digests; parses all 94 pointers; performs bounded local control-flow exploration through the dispatch cases up to their common tail, including delay-slot argument assignments. Calls to other functions are not recursively expanded, branches are conservatively explored, register resolution is approximate (not a cycle-accurate MIPS interpreter), and unknown arguments are retained as ?. The local scan is not a proof that every candidate path is reachable, nor a complete interprocedural transition graph. In particular, shared tail paths may represent alternative state branches; a partial set of captured literal IDs must not be treated as exhaustive.

Format of local call cells: virtual call-site address = receiver:requested hexadecimal ID; multiple candidates are separated by /. Receiver self/target/partner/linked means an abstract local pointer origin, ? means unresolved. A blank cell means no direct call of the tracked type found in that bounded local walk, not absence of transitions or animations. Both revisions' local walks resolved all direct control transfers inside the bounded dispatch region; subsidiary calls remain outside scope.

### Historical selected-label candidates (21 state slots; superseded)

The entries below are retained as the original selected-family inference, **not verified raw PMC labels**. For verified current labels use the [full archive join](state-pmc-audit/state_motion_join.csv). All entries below are **requested retail animation ID: historical label candidates**, not unique state names or assertions of runtime pose. Labels are sourced from the existing selected move-family inventory; repeated IDs with multiple labels remain ambiguous. For prototype motions above the insertion boundary use the previously verified +6 crosswalk, not blind equality.

| State hex | Decimal | Retail requested motion candidates (decimal ID: native label) |
| --- | ---: | --- |
| `0x05` | 5 | 89:run_orp |
| `0x09` | 9 | 79:mvgrpl; 76:mvgrpl_ |
| `0x0A` | 10 | 78:rgrplbk; 77:rgrplbk |
| `0x10` | 16 | 75:cnrrec |
| `0x1E` | 30 | 57:iriwhip; 55:iriwhip |
| `0x20` | 32 | 89:run_orp |
| `0x27` | 39 | 113:tbksm |
| `0x29` | 41 | 58:kikmajo |
| `0x2B` | 43 | 32:clmbuck |
| `0x2D` | 45 | 82:ext2rop |
| `0x2E` | 46 | 7:aprclim |
| `0x30` | 48 | 103:tbkljum; 103:trnddt_ |
| `0x31` | 49 | 106:tbksta |
| `0x32` | 50 | 34:cnrstnc |
| `0x33` | 51 | 104:tbsitid |
| `0x37` | 55 | 35:cnrrdst |
| `0x41` | 65 | 113:tbksm |
| `0x49` | 73 | 87:tbkljum |
| `0x50` | 80 | 8:aprnhtd; 9:aprnhtd |
| `0x53` | 83 | 101:ftchktb; 101:punkikc; 101:thrtoro; 102:thrtoro; 102:trnddt |
| `0x55` | 85 | 101:ftchktb; 101:punkikc; 101:thrtoro; 102:thrtoro; 102:trnddt |

The remaining states are inventoried by address and local transition evidence but do not have an animation-label match in the selected existing inventory. Direct local calls may choose dynamic IDs or fall through helper routines. The full base_pw.pmc/PCH inventory and clean emulator traces will be required to recover more state names, actual motion assignments, transitions and L2 eligibility across real wrestler/action combinations. State names used here are research descriptions, not recovered developer enum identifiers.

## Reproduction and verification

Run with original extracted overlays, without modifying files:

```sh
python tools/audit_gameplay_states.py /path/to/prototype/GAME.OVR /path/to/retail/GAME.OVR --move-labels native-cpp/pmc_move_families.inc > gameplay_states.csv
```

Original audit generated 94 ordered rows, all pointers aligned/in the verified dispatch region, 21 rows with selected-family label candidates. Subsequent raw PMC verification supersedes those labels and confirms state 0x49 requests 87:RPRN; 34 state slots have raw label associations. The original four SHA-256 digests were rechecked unchanged. No emulator run or in-game testing was performed for this milestone.
