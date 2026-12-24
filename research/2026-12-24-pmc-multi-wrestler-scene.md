# 2026-12-24 — 60-instance wrestler scene preview

## Purpose

The previous viewer displayed only a same-mesh comparison when both PMC records were in the same bank, the response-role flag was set, and durations matched. Weapon attacks can instead have a PCH response ID with a different duration or flag. The new scene supports one primary wrestler (selected in the MOTEX.BIG tree) and **59 independently configurable opponent slots**. This is a desktop preview feature, not a recovered PS1 gameplay mode.

## Controls

1. Mount retail or July prototype and select a skeletal wrestler model in MOTEX.BIG. Choose any PMC bank and move as before.
2. Click **Opponents (59)** beside the participants filter. Select any of slots 1–59 and any available wrestler/costume in its dropdown. Choices are not consumed when a slot uses them; selecting the same wrestler in every slot is allowed. A slot may also remain Unused or be hidden.
3. Choose Automatic/native response, Roster idle, Manual PMC record, or Bind pose. Automatic selection has a default and four conditional response indices. Manual selection exposes each available PMC bank and valid records. Set independent XYZ, yaw, visibility, prop attachment, and optional root travel. Changing an opponent does not alter the primary character/animation selection. The dialog pauses the clock and resumes the current scene tick on save when possible; cancelling leaves assignments unchanged.
4. Apply a slot or change to another slot; Fill all with this copies a selected wrestler/settings while keeping each slot's position and yaw. Fill roster cycles the asset choices. Auto-arrange lays out 59 distinct positions; Clear all disables slots and automatic first opponent. Save scene applies changes. Configuration persists while navigating models on the same mounted disc and resets on disc change.
5. In the default configuration, slot 1 is unused but automatically instantiates a same-wrestler partner when an available native default response is found. To use a different opponent choose its model in slot 1; to suppress the fallback uncheck Auto first opponent. No automatic partner is invented for a solo move.

The full selector uses the decoded model layouts in MOTEX.BIG, including alternate/hidden models and compatible CAW-model assets, not a fixed roster list or a restriction to 59 names. Static-only models can be shown but do not gain a fabricated skeleton. The prototype has 86 named _psx P3O files (85 skeletal, one static) and retail has 87 (86 skeletal, one static), all successfully decoded. The source asset name is included alongside the identity so aliases and costumes remain distinct. Runtime PTL links use the mounted LINKINFO mapping.

## Native ID evidence and timing

The PCH response fields at offsets 14, 16, 18, 20, and 26 supply the recorded response IDs. The viewer validates the revision's PCH table, accepts a valid distinct native response ID even if the response-role flag is unset, and looks for a unique valid row within the primary bank, then the selected opponent's own native bank, then shared gameplay/weapon/reversal banks. It does not select arbitrary unrelated wrestler banks. If no response can be resolved, an explicitly assigned automatic opponent plays the revision-specific FE idle (or bind pose). The implicit first partner is absent in this case.

Example verified in both supplied DATA.BIG archives:

| Revision | Attacker | Native default response |
|---|---|---|
| July prototype | BATSWNG 143, 23 ticks | FRHDHIT 275, 30 ticks |
| Retail | BATSWNG 149, 23 ticks | FRHDHIT 281, 30 ticks |

The 30 Hz scene duration includes the longest selected reaction/manual clip; the primary and native reactions retain their own tick timing and hold their final frame if shorter than the scene. Manual/idle loops use their own durations. There is no time stretching. The actual hit-frame trigger delay, contact-space placement/mirroring and exact victim synchronization are not recovered; the initial grid is a visualization layout and can be adjusted manually. The original native PMC/PMO decoder, model-space attachment joints and texture inputs are retained. No native gameplay crowd size is claimed.

## Renderer and resource handling

- One decoded model and linked texture set per asset key, cached PMC bank directories/clips, and one native pose calculation per distinct model/clip/tick/root setting per frame. Rigid prop attachments use the prior verified PMO tracks but remain native-derived model-space approximations.
- Combined model positions are transformed with Q12 yaw, texture and index bases are rebased without mutating original meshes, and invalid transforms are rejected before changing the merged buffer. Stable transformed bind-pose references keep camera fit independent of animation. Duplicate models share material slots. Unused and hidden slots do not pose or add mesh geometry.
- Vulkan, OpenGL, D3D11, D3D12 and software continue to consume the existing common draw stream; all original filtering, camera, render resolution, effects, PNG and bind-pose OBJ controls remain. The detailed render OSD includes wrestler count, unique opponent poses and shared material sets.
- The GPU scene builder caches topology-dependent UV island remaps and packed material/mip data, invalidated on texture changes, topology, filter or sampling changes. Animated coordinates are always taken from the current source model. The cache reduces repeated CPU work; the existing backends still upload their draw buffers each frame. Hardware instanced drawing, GPU skeletal skinning, frustum culling and persistent GPU texture allocation are not implemented in this pass.

## Verification

The portable synthetic regression exercises all 59 slots, duplicated selections, unique position grid, response selection, different-duration timing, merged 60-instance geometry and shared material bounds, cache invalidation and current animated coordinates. The real-asset audit loads both original archives, all named _psx models and the real BATSWNG/FRHDHIT pair with PMO weapon. It tests counts 2, 4, 8, 16, 32 and 60, with distinct skeletal models and duplicated opponents, including first and final response ticks. It prepares a filtered GPU draw stream and a small software preview.

```
MayhemPmcSceneAudit prototype DATA.BIG MOTEX.BIG PSX.EXE
MayhemPmcSceneAudit retail DATA.BIG MOTEX.BIG SLUS_009.63
```

Timing is CPU-side scene assembly + filtered GPU draw-stream preparation in the local Linux audit; cold includes initial material build, warm uses the cache (three samples). It excludes actual GPU submission, rendering, 4K/16K MSAA, driver overhead and presentation. The audit uses same-stem PTL links when available rather than the runtime FILESYS.BIG link table. No actual user's PC FPS claim.

| Actors | Prototype distinct warm ms | Retail distinct warm ms | Prototype duplicate warm ms | Retail duplicate warm ms |
|---:|---:|---:|---:|---:|
| 2 | 0.39 | 0.27 | 0.14 | 0.40 |
| 4 | 0.29 | 1.13 | 0.32 | 0.54 |
| 8 | 0.89 | 2.39 | 1.35 | 0.50 |
| 16 | 1.55 | 2.83 | 0.81 | 1.16 |
| 32 | 4.40 | 7.40 | 2.12 | 2.35 |
| 60 | 15.35 | 21.93 | 5.79 | 4.81 |

At 60 actors the latest cold distinct-material build took 97.50 ms (prototype) and 94.14 ms (retail), versus warm 15.35 and 21.93 ms. An earlier run measured 8.38 and 14.84 ms warm, illustrating host load variation. These timings are indicative, not an end-to-end FPS benchmark. Actual Windows GPU presentation, visual attachment/contact accuracy and hardware limits remain to be verified.
