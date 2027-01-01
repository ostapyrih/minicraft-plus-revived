# Gameplay acceptance

The reference is the Java client at `65420db46b8a32fdc81182d1eb7468e959051671`. Every shipped gameplay decision requires a reproducible comparison. This includes mixed methods that select movement, camera position, animation, input actions or persistence behavior before calling a platform API.

## Required evidence

1. Map each ported decision to the upstream symbol, production C++ path and executable fixture. Keep missing and partial paths visible. A new mechanic without a reference needs owner review before implementation.
2. Run the pinned Java code and production native code with the same initial world, input sequence, time and random draws. Compare the return value, state changes and ordered side effects after **each** call. Cover success, refusal, boundaries, repeat inputs and transitions. Include coordinates, inventory, tile changes, damage, timers, events and RNG consumption wherever relevant.
3. Record an input that reproduced the defect, the first divergent field and the rerun after fixing it. Exercise the same path through Mono and Color controls and save/reopen. For shared behavior also run nearby and server checks from AGENTS.md.
4. Obtain explicit owner approval before any simplification. Document the decision, scope, affected symbols and approval reference. Continue reporting that difference. No exception converts a mismatch to a one-to-one match.

## Running the checks

Use a full Git checkout, JDK 21, C++17, Python 3 and Pillow. For a shallow checkout fetch the pinned commit first. From the repository root run

```sh
python arclet/tests/test_acceptance.py
python arclet/tests/parity.py --movement
python arclet/tests/native_build.py walk_test
python arclet/tests/walk_studio.py PATH_TO_SIMULATOR
python arclet/tests/nearby_studio.py PATH_TO_SIMULATOR
python arclet/tests/wasm_session.py PATH_TO_STUDIO arclet/build/minicraft-plus.server.wasm --walk
python -u arclet/tests/parity.py
```

The first command tests the decision rules. The second isolates movement. The next four test save and network boundaries, Studio controls, four nearby clients and WASM authority. Only the last runs the full comparison suite. The GitHub Actions job runs the decision tests and full suite. Inventory regeneration (`--inventory`) only writes reviewable metadata. Review both TSV diffs. The Java source fingerprint is independent of these files.

**Release requires a successful full run and review of the evidence above.** A nonzero exit blocks acceptance. Missing, partial, blocked and unpaired declarations remain open even if every registered fixture passes. The inventory includes unimplemented Java methods because there is no verified boundary between absent and partially ported behavior. A blocked count therefore measures unresolved declarations, not broken features. Never infer completion from a ratio of cases or lines.

## Movement scope

The focused test executes the upstream Mob and Entity movement bodies, tile-boundary calculation and direction selection on controlled cardinal lanes. It exercises production Game::walk and compares displacements in Java pixels, movement success, facing, walk counters and changes in the walking pose for a constant facing. The test extracts both pose decisions from the respective renderers. The driver combines the tile coordinate with the signed sub-tile offset. Each trace starts at the centre of tile (0,0). Open lanes, adjacent solid tiles, reversals and turns are covered.

Entities are absent and tile callbacks are inert in these fixtures. Full Player.tick scheduling, held input timing, moving entities, camera scrolling, swimming, knockback, special tiles, rendered pixels and save/reopen remain separate evidence requirements. Passing the focused test grants no automatic credit for whole Java methods.

## Simultaneous Mono and Color review

Every visible change needs both presentations in the same review. Reject a missing Mono sprite, a Color-only gameplay cue, or a proposed follow-up for the second display. Check each changed state at native size, including a stationary scene and a scrolling one when applicable.

- On Mono (128×64) inspect silhouettes against light and dark tiles, foreground outlines, direction, adjacent obstacles, animation phases, growth stages, and text clipping. Background detail must stay fixed to world coordinates during scrolling.
- On Color (160×120 logical) check the corresponding states and the scaled panel. Use identical input and save data. Pixel identity between different resolutions is unnecessary. Verify identical gameplay results and persistence.
- Run the commands below. Inspect matching captures for the changed scenes. Include the results and any untested hardware in the review. Check frame time and memory on affected devices or emulators when renderer cost changes.

```sh
python arclet/tools/prepare.py check
python arclet/tests/assets_test.py
python arclet/tests/profiles.py PATH_TO_SIMULATOR
python arclet/tests/walk_studio.py PATH_TO_SIMULATOR
```

### Mono and Color reference frames

Studio 128×64 Mono and 320×240 Color captures from the classic starting world using `tests/mono.input`. Inspect the helmet against grass, the animal near the shore, the stair direction and the tree line.

| Frame 8 | Frame 13 |
| --- | --- |
| ![Starting position on Mono](docs/mono-start.png) | ![Walking south on Mono](docs/mono-walk.png) |
| ![Starting position on Color](docs/color-start.png) | ![Walking south on Color](docs/color-walk.png) |

Run `python tests/tree_pairs.py` for the upstream species sampler, all 256 neighbor maps for each of the seven tree types, and every Color atlas pixel. Run `python tests/tree_studio.py SIM` and `python tests/stairs_studio.py SIM` for the final framebuffer. Transparent pixels must show the expected substrate. The stair test uses temporary camera positions on the starter map and reads the ground choice from Java. The tree comparison fixes the Simplex seed. Java shares mutable generator noise across levels. Arclet uses the last underground initialization seed (Gem) for stable species across saves and peers. Changes to the Java noise state during later exploration remain unverified.

SDK 0.2.11 builds the package at 437,056 bytes with the new tree art and search. The previous menu package was 425,072 bytes. Static terrain and species caches add 480 bytes plus their coordinate and seed keys. Installed Mono ESP32-S3 QEMU on OS 0.2.30 reported 9,520 bytes peak internal heap and 2,100 bytes remaining task stack on the first world creation run. This does not measure a physical board.

## Simulation and file-backed world checks

- At 50 ms of live play with no input, the expected clock change is three ticks. An idle world previously advanced zero times. Verify irregular frame durations, paused time, every phase boundary, day rollover and first-day status against the pinned Java updater in `tests/daylight_pairs.py`. Clock agreement alone leaves AI, stamina, hunger, crop scheduling and spawning unverified.
- Run `tests/world_files.py SDK SIM` against the actual game and a fault-injected named-save implementation. Require 1,200 construction edits, 120 filled chests and 400 plots to survive eviction and traversal in reverse. Check cancellation on a failed append, CRC failure, wrong-slot rejection and complete restoration. Verify moving and idle runs on both displays with two cold launches each.
- Run `tests/profiles.py SIM`, `tests/walk_studio.py SIM`, `tests/depth_studio.py SIM` and `tests/checkpoint_studio.py SIM`. Compare uninterrupted and restarted frames at the same live simulation time. Require identical positions, clock progress, inventory, terrain and both display profiles.
- On the memory-constrained Mono target, install the package, enter a world, move, use HOME, relaunch from the library, reopen the same slot and exit again. Inspect both game exits and stack watermarks. A first-frame capture cannot establish that reopening is safe.
- Require four mixed Studio clients and a separate WASM replay. Commands and retransmissions must never advance time. Test every connected seat, seat zero leaving, and a stationary player blocking growth. Run the large-world test with `--nearby`. Require a saved wall to block all four players, reversed packet order to reconstruct the correct per-seat window and no guest world file.
- Run `tests/chunk_pairs.py` for signed positions, local indices, timer mutation and tile sampling with identical bounded draws. Check a full 9 by 9 neighbourhood, floor inactivity, eviction, failed writes, death and cold re-entry. Keep unloaded AI, random-sequence parity and high-density multi-player stress open until independently verified.
- Run `tests/achievement_pairs.py` against the Java craft reward branch for every available recipe with and without ingredients. Confirm both simulator profiles write local woodcutter and plank progress. In WASM, verify separate actors across a retry and reconnect. Record live platform synchronization separately.
- Run `tests/menu_pairs.py SIM` and `tests/menu_audit.py SIM EMPTY_OUTPUT_DIRECTORY` and review each panel against the [menu inventory](docs/menu-audit.md). Verify cancel restores the selected row, both settings survive restart, award navigation wraps and local unlocks persist. For each Java route, compare available actions, selection, return destination and side effects under equivalent input. Review clipping and focus on both panels. Keep unpaired routes open even if the captures differ from each other.

## World and item menus

Run from the Arclet project with the stock Studio simulator and a JDK. Keep the Java and controller checks separate.

- `python tests/world_menu_pairs.py` executes the pinned Java seed parser and compares survival availability and stable recipe sorting for the same supplied recipe and stock vectors. The Java stock adapter models quantities only. This cannot establish stack order, capacity or catalog completeness.
- `python tests/initial_surface_pairs.py` compares generated tile and data bytes. `python tests/native_build.py generator_identity_test` also exercises every type, theme and village flag through the native generator cache and session codec. Reject changes to an existing preset's identity.
- `python tests/world_menu_studio.py SIM` exercises creation, duplicate rejection, copying, renaming, deletion and cancellation, scrolling, hosting selection and profile settings. Verify the destination CRC and unchanged source bytes, then reopen and modify only the selected world.
- `python tests/search_pairs.py` compares the Java Menu.tick match scan and page-index update against the inventory and seven recipe lists. Check matching counts, wrapping, mixed case, empty and missing queries. This comparison checks the destination row only.
- `python tests/item_menu_studio.py SIM` requires actual harvesting, crafting, stock changes, search, equipping, stowing and planting on each panel. `python tests/nearby_studio.py SIM` must also craft after a remote harvest with distinct inventories.
- `python tests/menu_audit.py SIM EMPTY_DIR` captures layout states. Inspect the keyboard, generation, controls, options, crafting costs and empty bag on both displays. Check nonempty inventories with the item controller scenario. Record firmware size and QEMU stack and heap measurements separately.

Keep the full parity gate open for missing world modes, generation sizes, settings, stock mutations and UI flows listed in docs/menu-audit.md. A controller success alone is insufficient to close a Java comparison.

## Ordered bags and floor items

- Run `python tests/inventory_pairs.py`. Compare ordered slot contents and floor quantities after split, refill, removal, one-item and whole-stack drops, crafting with and without room, and a refused craft. Use the actual Java Inventory, InventoryMenu drop branch, Recipe and Player pickup methods with isolated dependencies. Compare hand-first pickup with free and full bags. Compare a full bag with two separately worn iron picks against Inventory.getItemData and ToolItem.getData, single and stacked bucket exchanges, full inventory spill, cancelling a cast, 140 overflow units, bare-handed rock loot and felling a tree with the axe held or in the bag. For five launch seeds in each of four layouts compare 12,828 live ItemEntity frames including lifetime and integer x, y and height on open ground, against solid walls, crossing a moving mob and encountering a repositioned workbench.
- Run `python tests/native_build.py inventory_test` and `python tests/native_build.py chest_test`. Require independent wear, duplicate command protection, seat-specific pickup after the delay, expiry, no partial spend on exhausted floor space and cold snapshot round trips. With all four hands and bags holding separate worn tools and the floor and grave pools filled, the tested snapshot occupies 6,823 of 7,168 bytes before the seed and village allowance.
- Run `python tests/item_menu_studio.py SIM` on both panels. Verify cancellation, slot order after stowing, one-item, whole-stack and held drops. Cold reopen must preserve the quantity, launch point, floor and seed and advance the age. Inspect the bag, crafting costs, action menu and on-ground item on Mono and Color.
- Body bit 7 adds ordered bags, hands and floor entries after the existing body. Bit 6 selects sparse stock totals for large extensions. The optional walk wrapper remains outermost. Legacy totals are reconstructed in ID order. Totals above the slot budget can be reduced by dropping visible stacks. Use matching builds for peers.
- Run `python tests/world_files.py SDK SIM` for actual save/reopen, including duplicate tools with distinct wear, full bags and held stacks. Check both panels. Native inventory tests also require dye vat placement, crafting with an extended ID, truncated packet rejection and deferred release when an active item expires. Fill the bag, 192 active entries and all 32 deferred batches. Damage must leave the target alive until the largest loot roll can fit.
- Full acceptance remains open. The paired recipe/drop scenario uses planks. The broader parity suite checks all 195 recipe definitions separately. Complete item effects, continuous furniture pushing, exhaustive pickup timing, score, sound and the finite floor pool remain outside the demonstrated match. The legacy death ledger can represent one wear value per type. A kit with another worn copy stays intact on defeat if that transfer would lose wear.

### Catalog and floor regression tests

The first floor stress case kept only 64 of 180 drops. At comparison 9668 the moving workbench gave x=1038 in Java and 1037 in the port. The first watering case returned 0/19 instead of 1799/147 for contents and crop data. Dye failed to consume, Speed started at zero instead of 4200, breaking stone brick missed wear, and 91 of 576 placement cases differed. The Air Totem spawned one row too high. TNT at offset (-5,-32) initially dealt zero instead of one due to truncation before the final point of damage.

- Run `python tests/catalog_pairs.py`, `python tests/material_pairs.py`, `python tests/potion_pairs.py` and `python tests/utility_pairs.py`. Check placement, removal, stamina, durability, potion actions, watering thresholds, the actual Java TNT tick through removal and all 4,225 integer damage offsets. The TNT fixture supplies a fixed entity list. It does not test the world's spatial query.
- Run the root parity suite for sheep, summons and movement. Run `python tests/catalog_studio.py SIM OUTPUT_DIR` to check a catalog world, inventory, effect persistence, re-summoning and identical Mono and Color saves. Inspect both captures and run `python tests/assets_test.py` for the packed textures and masks.
- Keep the 64-bit page mask. Inventory flag 16 includes effects for all seats. Count marker 127 adds an extended floor count. The high age bit stores settled state. The high wizard phase bit records a previous victory during a second fight. Reject invalid flags and truncated packets.
- Open work includes Haste against spawners, unrestricted Escape landing search, continuous furniture pushing, explosion effects and awards, and exhaustive per-item interactions. The workbench fixture moves the obstacle between ticks. It does not exercise a player dragging furniture. The floor budget is shared and finite.

The original menu archive ended after eight help records. Reading the first inventory book failed at index 8. Run `python tests/menu_pairs.py SIM` to verify every word of the two inventory books on both displays against the English locale and original Antidious resource. The additional Studio controller case opens the equipped Antidious, advances, goes back, closes and reopens it. This checks handheld pagination and content, not desktop line breaks.

Run `python tests/wasm_session.py STUDIO_DIR build/minicraft-plus.server.wasm --beds`. The old route reached turn zero with 192 drops and no wood because input alone no longer advances time. Compare every native and Studio packet including the intervening tick events, pickup delay, natural wool collection, crafting, bed placement, four votes, wake and duplicate final vote. The tested route used 325 original commands and 6,781 tick packets.

### Passive movement, reach and camera regression

- Run `python tests/passive_pairs.py`. The old cow jumped to (0,-16) at seed 1, tick 12 while Java stayed at (0,0). Compare 64 runs of 90 ticks on open grass using the actual MobAi.tick, Mob.move and PassiveMob.randomizeWalkDir with identical per-tick random inputs. This isolates walking from Java's lifetime, time potion, random stream ownership and obstacle queries.
- Run `python tests/reach_pairs.py`. At offsets (-8,-8) facing down the old action selected (0,1) and Java selected (0,0). Check all 1,024 facing/offset combinations and 11,236 paired attack and interaction box tests against Player, Entity and Rectangle. Run `python tests/native_build.py walk_test` and `python tests/native_build.py wool_test` for moving bodies, cooldown, serialization, approach and contested shearing.
- Run `python tests/swing_studio.py SIM` on both panels. Compare the downward slash against the original hud.png mirrored halves, a control with no attack and expiry after five simulation ticks. The Mono mask combines occupied source pixels in each 2x2 square.
- The previous nearby controller route struck from beyond Java's interaction range. Approach the tree before using A, wait for pickup and cross the drops. Keep the end position, awarded items, reconnect and identity assertions. Test both profiles with `item_menu_studio.py`, `nearby_studio.py`, `nearby_resume_studio.py` and the WASM sleep route.
- Full combat parity remains open. Passive movement uses the world tick and a deterministic input tape. Hostiles, distant simulation, the entire Java collision system, attack stamina, bare-hand harvest damage and every tool animation have not been paired here.
