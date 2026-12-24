# 2026-12-24 — Reconstructed CAW wrestlers (Damian and Super Calo)

These are **editor-defined CAW combinations**, not recovered native fixed presets or additional playable PS1 roster entries. The original 12 composed fixed recipes, body/hair choices, IDs, exports and disc data are unchanged. No original asset files or rendered asset dumps are committed. Every preview decodes user-mounted original data.

## Asset and selector evidence

The bounded retail MIPS replay starts with template NONE (parameter 3 choice 0), BARE 1 (parameter 4 choice 0), and then applies these deliberate user-editable appearance choices. The resulting native indexed operations and per-plane CRCs are generated into a separate metadata table. Prototype is a retail-reference replay using its own CAW_PSX.BIG, not an independently recovered prototype wrestler recipe.

| Editor recipe | Native parameter/choice | Original scoped records |
| --- | --- | --- |
| Damian mask | 9/14 | heads/hdmE |
| Damian top | 14/6 | chests/chcC, backs/bkcC, arms/acuC, acdC |
| Damian gloves | 27/12 | arms/hguC, hgdC |
| Damian lower | 30/1 | legs/lf1, lb1 |
| Damian arm clothing | 38/1 | arms/amu2, amd2 |
| Super Calo mask | 9/29 | heads/hdmV |
| Super Calo lower | 30/13 | legs/lf13, lb13 |

All 11 Damian and three Super Calo source records are used. Left/right arm groups share source records as the native dispatcher directs. Original generic BARE 1 base head and skin are deliberate substitutes. Damian has generic bot1 footwear; Super Calo has generic chest/back/arms and bot1 footwear. No unique wrestler-specific boot, body geometry or skin palette assignment was discovered. Default Large/bald/working CLUT 1 is a neutral editor starting point, not historical evidence. The named CAW parts are not proof that either wrestler was ever playable. The alternative prototype CAW.BIG is not used because it lacks the two Damian glove records and differs from the native PSX source.

## Browser and scene

Open MOTEX.BIG → Create a Wrestler → Composed CAW templates → Reconstructed CAW Wrestlers. Each character expands to the native Small/Large/Powerful geometry, hairstyle and working CLUT 1–6. Native working palettes derive from the original palette 0 with the selected palette's indices 2–33; palette 0 is not selectable as a skin. The tree and 67-slot dialog share canonical keys; optional palette suffix distinguishes every selectable appearance in the asset cache. Prototype mohawk is deliberately unavailable for both reconstructions because its native head/hair replay differs from retail. This is the same gate as the fixed template path, not a claim that the prototype lacks mohawk geometry.

All other template behavior is preserved. Both provisional CAWs are manually selectable for any role; the existing Include available CAWs option enables automatic fill. No changes to default non-CAW roster eligibility, commentator/referee assignment or the original body selector. Existing PMC roster-idle/manual animation support applies, but no wrestler-specific moveset is claimed.

The reconstructed nodes support local bind-pose OBJ/MTL preview export with composed PNG material slots in original order. They remain virtual (raw archive member export disabled). Export comments explicitly mark provisional generic components, and the code does not write back to game files. Original fixed-template OBJ policy is unchanged. No external wrestler-specific artwork or missing texture reconstruction was used.

## Verification

- Native replay with original retail executable, FLUFF overlay and the two PSX archives: all expected sources and indexed outputs; prototype equivalent for seven of eight hair choices. Unknown archive CRCs remain rejected.
- 144 retail + 126 prototype body/hair/palette appearances per new recipe (540 combined), checking every material binding and cross-revision indexed/RGBA equality on the supported variants. OBJ/MTL/PNG bundles checked for both recipes, all supported hairstyles across both revisions.
- Previous 12 fixed native templates: 24 retail + 21 prototype body/hair maps each, unchanged.
- Native scene audit: 72 original template variants and 72 reconstructed variants (bald/short hair, three bodies, reconstructed palettes 1–6), separately assembling 67 distinct appearance keys with native FE idle in all role positions on retail and prototype; regular 2/4/8/16/32/60/67 scene cases exercised as well. This is a CPU/GPU data assembly audit, not PS1 runtime gameplay or a guarantee of real-time hardware FPS.
- Optional local software renderer diagnostic reads original archives and outputs comparative front/back bind-pose previews; no renders committed.

Reproduce the metadata:
```sh
python tools/generate_caw_reconstructed.py SLUS_009.63 FLUFF.OVR retail-CAW_PSX.BIG prototype-CAW_PSX.BIG native-cpp/caw_reconstructed_recipes.hpp
MayhemCawCompositionTest retail-CAW_PSX.BIG prototype-CAW_PSX.BIG retail-MOTEX.BIG prototype-MOTEX.BIG
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63 CAW_PSX.BIG
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE CAW_PSX.BIG
g++ -std=c++20 -O2 native-cpp/caw_reconstructed_preview.cpp -o caw_preview
./caw_preview CAW_PSX.BIG MOTEX.BIG preview-output
```
