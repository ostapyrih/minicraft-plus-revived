# Arclet menu comparison

The pinned Java screens and the Arclet interface differ. This is a source inventory and a controller review, not pixel parity. The Java baseline is 65420db4. Arclet routes are defined in src/native_navigation.cpp, src/native_input.cpp and src/native_render.cpp.

| Java classes | Current Arclet behavior | Remaining differences |
| --- | --- | --- |
| TitleDisplay, PlayDisplay | Original title with Play, Options, Skins, Achievements, Help and Quit in Java order. Right opens Arclet multiplayer. | Play skips Load World on an empty profile. Left retains quick slots. No desktop update link. |
| WorldSelectDisplay, WorldGenDisplay | Scrollable named worlds, rename, copy, delete, checkpoints, seed keyboard, four types, five themes, villages and death chests. | Different row order. Initial square fixed at 128. Missing mode, difficulty, score time, quests and tutorials. |
| MultiplayerDisplay | Nearby, hosted world, invitation code, temporary practice and resume. | Arclet-specific transport and room flows. Persistent online catalog remains unavailable. |
| PauseDisplay | B then Left opens Return to Game, Options, Achievements, Save Game and Main Menu. Save resumes solo play. Main Menu defaults to Cancel. | Persistent solo saves only. World options and conditional quests are incomplete. |
| CraftingDisplay, RecipeMenu | B opens personal and adjacent recipes sorted by availability. Shows output, stock and costs. | Combined stations. Search cycles through matching rows immediately without the desktop scroll animation. All 195 recipes are imported. Some output interactions and ingredient sources are still missing. |
| PlayerInvDisplay, InventoryMenu, ItemListMenu | Right from crafting opens 27 ordered slots. A equips one stack. B opens crafting and stows it. Right in the bag or A+B with an item in hand opens Cancel, Drop one and Drop stack. | Controller action menu and reduced viewport. 192 live drops plus 32 deferred batches. Paired throws against walls, moving mobs and a relocated workbench. Continuous pushing remains open. |
| ContainerDisplay | Chest deposit and withdrawal. | Native item selection replaces desktop transfer navigation. |
| AchievementsDisplay | Browse 15 SDK declarations with Up and Down. The profile stores a local history of accepted unlocks. | No readback of earlier platform unlocks or other devices. The Java achievement catalog is incomplete. |
| OptionsMainMenuDisplay, OptionsWorldDisplay, ControlsDisplay, LanguageSettingsDisplay, KeyInputDisplay | Profile stores coordinates, autosave switch and interval, menu audio and gameplay A/B swap. Controls has a dedicated page. | English only. Missing general remapping, desktop graphics and FPS settings, resource packs and quest visibility. |
| SkinDisplay, ResourcePackDisplay | Select and preview the four built-in skins. Confirm saves the selection and triggers Fashion Show. | No external skins, resource pack browser or remote skin replication. |
| QuestsDisplay, TutorialDisplayHandler, BookDisplay, InfoDisplay | Help includes all four original books. Left and Right turn pages. B restores focus. | No journal or guided tutorial. Text wraps to each panel. |
| SignDisplay, SignDisplayMenu, OnScreenKeyboardMenu | D-pad keyboard for world names, seeds and list searches. | Up+B edits the query. B+Left and B+Right select previous and next matches. Restricted character set, no sign editor. |
| LoadingDisplay, LevelTransitionDisplay, PlayerDeathDisplay, EndGameDisplay | Changes occur in the play view with native feedback. | No matching transition, death and score flows. |
| PopupDisplay, TempDisplay | Native information, confirmation and backup prompts. | Different lifecycle and dismiss controls. |
| Display, Menu, RelPos | SDK drawing, native navigation state. | Framework helpers rather than separate destinations. |

Run `python tests/menu_audit.py SIMULATOR EMPTY_OUTPUT_DIRECTORY` to enumerate the Java screens and capture both display profiles. The script checks resolution, panel color counts and distinct frames. It does not infer a match from a screenshot or a matching class name.

## Verification record

The Studio controller pass covers 28 states per panel. Run `python tests/menu_pairs.py SIMULATOR` with a JDK. It compares title pixels, menu order, all book words, and navigation against the Java turnPage method with rendering stubbed out. The books occupy 62 pages on Mono and 25 on Color. The Mono logo uses the light foreground only. The Color logo uses the RGB565 palette and 2x panel scaling.

The separate Mono ESP32-S3 QEMU check covered installed solo play, HOME and reopening the slot. Both launches exited cleanly. The game task had 2,132 bytes minimum stack headroom. It did not test a physical panel or the radio. Studio loopback, WASM and local SDK award delivery are separate checks.

## Device and transport checks

The SDK 0.2.11 development package grew from 411,112 to 425,072 bytes. On Mono ESP32-S3 QEMU, generation and reopening left 2,132 and 2,164 bytes of stack respectively. Internal heap peaked at 9,520 bytes on both runs. The world list caches up to six 37-byte titles to avoid idle flash reads. These measurements cover the installed solo path. They do not measure radio use or peak stack during multiplayer.

On both profiles, the world controller test created 27 worlds, reopened the extended key, checked the copied file checksum and entered the Nearby host browser. The item test harvested wood, crafted planks, searched the list, equipped an item and planted an acorn. Visual inspection covered generation, keyboard, crafting, empty inventory, controls and settings on each panel. The seed and recipe test compares 16 seed inputs and 64 supplied stock and station scenarios against Java. It does not validate the full recipe catalog.

The stock simulator checks menu navigation, local persistence, four-player Nearby and cold rehosting. The separate seeded Nearby test captures the terrain layer in a temporary build before sprites obscure it. A cold replay checks every terrain pixel across water animation phases. Replacing the guest's seed must produce a mismatch. This layer test does not check mob or peer placement.

## Inventory and drops

Reviewed the empty and occupied bag, ingredient list, selected drop action and dropped plank on both Studio profiles, plus generation, controls, keyboard and options. The bag reports occupied slots out of 27. Item art uses the original 8×8 color sprites and 101 explicit Mono mask entries. The in-world color palette has room for 34 distinct item colors at once and uses the nearest already loaded color beyond that.

SDK 0.2.11 produced a 468,736-byte package. The larger actor and world states initially left the Mono canvas without a 1,280-byte allocation, leaving just the HUD visible. Each terrain cache now keeps its 128 entries with shared high coordinate bits and a shared layer. Check both the world pixels and allocator status after changing state sizes.

On ESP32-S3 Mono QEMU with firmware 0.2.30 the installed build displayed terrain and the player before and after HOME and reopen. Both exits returned zero with no failed allocations. Internal game heap peaked at 9,520 bytes. The two runs retained 1,248 and 1,504 bytes of stack respectively. Controls and drops were exercised in Studio. Physical hardware and radio remain unverified.

## Inventory and recipe verification

SDK 0.2.11 produced a 517,004-byte device package and a 131,096-byte server WASM. Studio verified the 27-slot bag, search, stack actions, held drops, pickup, crafting and cold reopen on Mono and Color. The same public control route produced identical saves. Recheck all 207 item masks and transparent Color pixels with `python tests/assets_test.py`.

The save scratch buffer shares the regenerable initial region cache. Startup copies a constant initial state to avoid a full temporary on the task stack. Mono ESP32-S3 QEMU with firmware 0.2.30 displayed terrain and the player before and after HOME. Both runs exited with code zero, no allocation failure and 9,520 bytes peak internal heap. Free stack was 3,800 and 4,152 bytes respectively. Physical hardware and radio remain unverified.

## Catalog, floor physics and books

SDK 0.2.11 built a 578,044-byte package and a 133,771-byte server module. The first uncompressed terrain art build failed flash relocation on Mono. The placed atlas now uses five-bit indices with an independent palette per tile. The handheld terrain cache stores three bits per tile. The full surface generator remains the test oracle for metadata.

On OS 0.2.30 in ESP32-S3 QEMU, Mono drew the first frame on launch and relaunch, opened a world both times and exited twice with code 0. Peak internal allocation was 9,520 bytes. The two stack readings were 3,828 and 4,180 bytes free. No physical board was used.

Inspected the world with a colored bed, wool, flowers, door, TNT, dyed sheep, clothing and a Speed timer, the inventory and the first two Antidious pages on both Studio profiles. The Mono patterns distinguish all wool, dye, clothing, bed and potion variants. Color uses 34 shared dynamic palette slots and selects the nearest displayed color once those slots fill. Test packed source pixels separately from the on-screen palette. See ACCEPTANCE.md for remaining gaps.

### Camera and game controls on Mono

A scrolling 128x64 viewport spans up to 17x8 cells plus neighbouring tree samples. The previous 16x8 terrain cache evicted visible columns and tree species were cleared at every tile crossing. The 20x10 terrain cache and rolling species window retain overlapping cells. In two instrumented Studio builds of the classic map, 12 cycles of six frames Down and six Up (144 gameplay frames after warm-up) reduced terrain cache misses from 403 to 38 and species evaluations from 72 to 0. These are counts, not timing measurements on physical hardware.

The 585,328-byte SDK 0.2.11 package launched twice in Mono ESP32-S3 QEMU, drew both first frames and exited with code 0. Peak internal allocation was 9,520 bytes and the two free stack readings were 3,668 and 4,212 bytes. Inspected approach, swing and harvested tree on both Studio panels. Measure slow frames during traversal, chunk writes and autosave on a physical Mono before closing the stutter report.
