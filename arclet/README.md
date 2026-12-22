# Minicraft+ for Arclet (playable development port)

Upstream: [Minicraft+ main at 65420db4](https://github.com/MinicraftPlus/minicraft-plus-revived/tree/65420db46b8a32fdc81182d1eb7468e959051671). The original Java game, artwork, credits and license remain in the fork. This is native C++17 for the Arclet game ABI; **not a Java wrapper or a complete recreation of desktop Minicraft+**.

## Play / build

Open **`arclet/`** in Arclet Studio, not the Java project root. With the Arclet SDK 0.2.1 payload and toolchain installed:

```sh
python -m pip install Pillow
python arclet/tools/prepare.py build       # regenerate sprites/rule tables, then native .arc
python arclet/tools/prepare.py bundle      # reproducible .arcb source package
arclet-studio sim arclet --display mono --window
arclet-studio sim arclet --display color --window
```

With a saved checkout but no Python imaging package, the pinned generated headers already work for **standard Studio Build/Run**. To refresh after changing source art, use the project build command above. The source bundle alone can be built with the SDK's standard build action; original-art regeneration requires the full fork. Use a developer/test key offline; no production signing or Store upload is needed.

- D-pad: move or turn toward an obstacle. A: harvest/attack, use stairs or a door. B: crafting/bag, or close. Left/right switches tabs, up/down chooses, A crafts/uses.
- Walk one tile down from spawn, then press A facing the tree until it drops wood. In crafting, choose **plank** to make two planks from one wood. In the bag you can place a plank on open ground in front of you. A workbench takes 10 wood; place it and stand adjacent for pickaxes, swords or a boat.
- In new maps the stairs two tiles right of spawn lead to iron; a short cleared passage there leads to gold, then a second passage to the gem/lava layer. Walk back along the same stairs. Existing saves are not rewritten. These guaranteed starter paths are a handheld adaptation, not upstream staircase-seed parity. D-pad facing blocked terrain + A mines; a pickaxe is needed for ore. Surface, iron, gold and gem/lava cave levels have native terrain rules; sky and dungeon progression are not playable.
- Local saves include position/depth, inventory, terrain edits, mobs and RNG. Exiting and restarting reloads them; game IDs/save namespace are shared on both displays. The pre-Color checkpoint's v1 save is migrated, not deleted. These are **not desktop Java saves**.

## Displays / assets

See [ARCHITECTURE.md](ARCHITECTURE.md) for the shared domain, native composition root and adapters. Drawing and HUD use Arclet SDK `ArcSprite`, `gfx`, and `game_ui` (no upstream Sprite/Rectangle/Screen renderer). Mono renders 8px sprites on a native 128×64 canvas. Pixel coverage and contrast are reduced **per source frame** with static dithering and transparency. Color keeps the original 16px artwork with exact RGB565-quantized colors on a 160×120 logical canvas (2× on the Studio 320×240 panel). Assets are generated into separate headers, never over the upstream PNGs. The current gameplay subset uses 101 upstream frames, 104 RGB565 colors. These are not counts of all desktop game artwork.

## What matches, and what does not

The runtime calculates pinned upstream's 3D OpenSimplex noise on demand instead of retaining the desktop heap's full noise planes. It uses surface, river/bank, forest, desert, rock and multiple cave biome formulas. To ensure safe, reproducible spawning, this port adds a landing/stair link and substitutes a seeded coordinate roll for upstream's wall-clock stair roll. **Same Java seed does not guarantee the same world or save.** Flowers retain their subtype in the generation result but currently share artwork. Tile view is cached; crossing a cache boundary does not change the terrain.

Currently playable: exploration, harvesting, 49 recipes, workbench/furnace/anvil/oven/loom/enchanter gates, iron/gold smelting, crafting wood/rock/iron/gold/gem tools and equipping armour, resource placement, doors, three cave depths, basic hostile/passive mobs, combat, hunting, wheat farming, shared chests, Sky/Dungeon, two bosses, and persistent terrain edits. Cheats, individually selectable partially worn tools of the same type, full hunger/stamina timing, complete inventory stacks/overflow, entity/stat variants, the rest of the crops, furniture, quests, boss behaviors, complete multiplayer and desktop-equivalent win progression are **not** complete. Current limits: 5 active mobs, 192 arbitrary edits plus 32 compact 8×8 harvest patches (see the measured capacity below), tile-coordinate range ±32,000; a full applicable edit pool refuses an unrepresentable new edit rather than overwriting old ones. Attacks/movement advance simplified world time, not the desktop 60Hz simulation. Color/Mono FPS on physical hardware is not measured.

## Verify

```sh
python arclet/tools/prepare.py check             # detect stale assets or generated rules
python arclet/tests/assets_test.py               # frame boundaries, masks, palette
python arclet/tests/parity.py                    # real Java vs native units + scoped coverage
python arclet/tests/native_build.py             # game, progression, co-op and persistence
python arclet/tests/architecture.py
python arclet/tests/profiles.py PATH/TO/STUDIO_GAME_SIMULATOR
python arclet/tests/depth_studio.py PATH/TO/STUDIO_GAME_SIMULATOR   # new slot, descend, reopen, return
```

`parity.py` needs JDK 17+ (the compiler module), C++17 and Python/Pillow. It parses the pinned Java client source **before** checking the inventory, compiles upstream code, feeds the same serialized inputs/states to native functions, and checks return values plus relevant mutations. The separate `mechanics.py` harness compiles unmodified selected Java method bodies with controlled clock/RNG and recording level/inventory/platform boundaries. It does not claim the whole Java client ran. Numeric climate comparisons use an explicit tolerance; inventory, tile/data, loot events, health/cooldown and knockback compare exactly. Missing expected pairs or inventory drift fail the command. Regeneration is a separate explicit `--inventory` action.

See [parity-inventory.tsv](tests/parity-inventory.tsv) for **each in-scope** Java declaration, native counterpart, evidence key and status, and [parity-excluded.tsv](tests/parity-excluded.tsv) for the separate **SDK replacements** and other out-of-scope declarations. The denominator is conservative: named methods/constructors from the single-player Java client, including missing mechanics. It is not a percentage of playable content. Camera, sprite timing, input decisions and save/load meaning are *not* waived with the SDK drawing/storage APIs. A passing pair establishes only the listed input domain, not all inputs; native save compatibility and full-platform behavior are separate tests.

The Studio scenario boots fresh Mono/Color, walks, harvests, crafts, switches bag tab, quits and relaunches. It verifies exact player state, visible canvas/colors and the reloaded frame. A host simulation is **not** a physical-device/QEMU performance result. No production release or Store upload.


## World menus and co-op

Singleplayer lists only three device-local save slots. Nearby host selects the same local slot; joining never copies another host’s world over one of yours. A nearby host can reopen its changed local map in Singleplayer. Online is separate: own-world list/create via the future service adapter currently says **Cloud not connected**, not “no worlds”. A private temporary practice room is explicitly nonpersistent; entering its code uses official Arclet Universal Sessions. No production service or credentials are substituted.

Four real Studio clients (two Mono, two Color) have joined, readied and played through the official nearby loopback transport. One shared tree generated one player's wood, the same player crafted planks, and all four authenticated transport seats moved. This does not demonstrate physical ESP-NOW or a deployed Development world. Studio nearby cannot admit new radio peers into an already-started room. Guest identity is not stable across new nearby rooms; host/world resume is supported, automatic guest-bag reassignment is intentionally disabled.

`src/coop/`: shared 4-seat single-writer rules and fragmented snapshots. `server/coop.cpp`: actual import-free game WASM; `src/adapters/coop_client.h`: SDK transport/lobby implementation. `src/storage/cloud_worlds.h` / `src/storage/online_catalog.h`: owner-scoped game adapters for future trusted storage/catalog, explicitly unavailable in live builds. See [ONLINE-WORLDS.md](ONLINE-WORLDS.md). Publish immutable Storage bytes before CAS of the Database manifest; tile and awarded inventory become visible together. The test fake uses real files, fsync, a CAS lock, and a new process. It is not a cloud deployment.

Additional reproducible tests:

~~~sh
python arclet/tests/native_build.py coop_test cloud_worlds_test
python arclet/tests/wasm_session.py PATH/TO/ARCLET-STUDIO PATH/TO/server.wasm
python arclet/tests/nearby_studio.py PATH/TO/SIMULATOR --players 4
~~~

## Progression checkpoint

The survival loop now supports tree → workbench → wood pick → rock and coal → furnace → iron ingots → anvil → iron tools → deeper gold/gem progression. Tool tier and remaining durability affect the running game; each type has one active tool plus fresh spares. Auto-selection is a deliberate port/UI difference. Ore hardness and drops, tool durability, damage and attack bonus are checked against the pinned Java methods. Current function coverage: **60 / 1169**, 17,103 same-input rows, 800 SDK replacements and 80 non-client declarations separate. Full source-game parity, named saved hotbar slots, all recipes, all crop types, remaining endgame mechanics, live cloud worlds and physical timing are not established.

`tests/progression_test.cpp` uses real game rules from zero inventory on controlled deposits (not a natural-seed journey); `python arclet/tests/smelt_studio.py <simulator>` demonstrates actual controller selection, costs and saved outcome in both profiles from a declared mid-game fixture. Wire schema 2 persists tool wear; old 22-item, pre-metal saves are accepted and seed/owned resources are retained.

### Hunting and cooking

Pigs drop raw pork; cows drop leather and raw beef. At a workbench, craft an oven with 15 stone. Place it next to you and cook one portion with one coal. Raw meat restores one hunger, cooked pork or steak restores three (bounded by the player's hunger cap). This build uses normal difficulty. Creature movement and immediate pickup are handheld adaptations, not desktop AI or physics parity.

The controller regression `python arclet/tests/food_studio.py PATH/TO/SIMULATOR` kills each animal, cooks, eats and reopens the locally saved world on both profiles from a disclosed mid-game fixture. `tools/recipe_ids.txt` freezes existing recipe numbers used in multiplayer commands, independently of upstream source declaration order. Append new IDs; never insert ahead of published ones.

### Shared chests

A workbench crafts one chest from 20 wood. Place it from the bag, face it and press A. Left = deposit, right = withdraw; select an item and press A to move one. Three chests of twelve stacks per world; a full chest or bag refuses rather than consuming the item. Item wear travels with a deposited tool. Two partly worn copies cannot simultaneously become the one active tool of that type in a player's bag. These are explicit handheld limits.

The authority resolves the chest from the actor's current position/direction. Shared slots, player inventory and the last accepted command are in the same revision. Wire/schema 3 reads previous v1/v2 saves; live peers must use the same wire version. Opening a v2 slot does not rewrite it until the next successful save. No change to production cloud availability.

Additional checks:
- `python arclet/tests/nearby_studio.py SIM --players 4 --chest`: four Studio processes, one deposit, three guests contest the last item.
- `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --chest`: real WASM module receives only ordinary commands from a new world and empty inventories; gather wood, craft and place workbench and chest, withdraw and retry.
- `python arclet/tests/save_upgrade.py OLD_V2_SIM CURRENT_SIM`: genuine old local saves reopen on Mono and Color; terrain and existing items survive a later write.
- `python arclet/tests/native_build.py chest_test cloud_worlds_test`: tool durability, full bounds, malformed records, duplicate receipt, failing CAS and separate-process restart with a local durable adapter.

### Sky entrance
In new worlds, head north from spawn. The hard-rock shell at (0,-6) needs a gem pickaxe; hands and lower tiers cannot open it. This is the upstream 200-HP hard-rock tile, not ordinary stone. Open the shell and use the stairs to visit the Sky. The Sky biome uses its existing source-derived generation rules; clouds are walkable and void blocks movement. The known gate is a compact, intentionally placed new-world feature; existing saves are not rewritten to insert it. The gate checkpoint preceded the Air Wizard described below. Save/wire 4 accepts prior saves but requires matching live clients. Test: `python arclet/tests/sky_studio.py /path/to/simulator` plays through the actual controller and resumes on both displays; to isolate the gate, only the gem pickaxe is fixture-granted. This is not a playthrough from fresh resources to 50 gems.

### Air Wizard (first boss)
The Sky now hosts one authoritative 2000-HP Air Wizard. Its charge leads into a spiral spark burst; at strictly below half/tenth health the next burst accelerates. An active fight, projectile positions, the defeated flag and the finishing player’s 5–10 Cloud Ore share the same saved revision. Re-entry and retries cannot respawn/reward that kill. Boss resummoning, score/achievements and subsequent bosses are not part of this checkpoint.

Arclet advances four boss subticks per player action, caps the spark pool at six, quantizes movement without a floating-point library, and tracks the acting player rather than running desktop continuous nearest-player AI. Knockback, contact and reward distribution are not full Java parity. `tests/wizard_studio.py` performs a 251-command fight from spawn on both displays using three gem swords and a gem pick (the **only** starting fixture). Restart halfway and after victory. `tests/native_build.py wizard_test` tests phase boundaries and competing seats; `tests/parity.py` includes the actual three-level Java doHurt chain. Current live wire/snapshot schema is **5**, with read compatibility for schemas 1–4. No live cloud or physical-radio claim.

### Dungeon (first playable region)
After defeating the Air Wizard, go down through the three caverns. In a new map, follow the short east passage from the gem-cave landing. Mine the obsidian lock with a pickaxe, use the stairs, and open the obsidian gate. The original source structure grids and DungeonBiome rules generate the gate, walls, lava, walkable obsidian, and rare ornate pools. New landmark edits never overwrite old saves. Structure precedence and per-cell RNG are deterministic handheld choices; dungeon chests, gardens and the complete endgame remain unported; see the later Knight checkpoint below. Existing in-game cloud and radio limitations still apply.

`python arclet/tests/wizard_studio.py /path/to/simulator --dungeon` runs the full 2000-HP boss, then both returns and all cave transitions to the opened Dungeon gate using the actual game controls (285 commands, only endgame gear seeded). Wire 6 includes the new layer/tile/item IDs and reads snapshots 1–5. Held/control inputs on Nearby/online are buffered in order (12 waiting intents plus one outstanding packet), rather than silently discarding every input between snapshot acknowledgements.

### Farming and food
Craft a wood hoe at a workbench. Use it from the bag while facing grass or dirt; grass can drop wheat seeds. Use those seeds on farmland. Wheat grows as players take actions; water within four tiles, neighboring farmland, and crop spacing affect growth. The current budget is eight cared-for plots per world (one plot ticks per world action); bare dry fields can revert to dirt. Move around or play while crops mature. Mature wheat drops 2–4 wheat plus a seed to replant. Bake 4 wheat into bread at an oven; bread feeds 2 hunger. Native and WASM share the simulation; previous saves retain their old terrain and inventory. Local snapshots/wire 7 track plot age/moisture and can reopen schemas 1–6. Fertilizer gameplay, other crops, dropped item entities, and scoring are not implemented. The pinned Java crop moisture post-increment behavior is preserved deliberately.

`python arclet/tests/farm_studio.py /path/to/simulator` exercises the buttons on both displays using a disclosed walled garden, workbench, oven and five wood; no seeds, crops, tools or food are granted. A separate native test covers a replayed contested harvest, conservation and corrupt plot snapshots. This is fork work after the single Developer Console candidate; it is not an additional build submission.

### Obsidian Knight (post-Dungeon checkpoint; not in the 0.1.0 Development candidate)
After defeating the Air Wizard, reach the Dungeon, open its **north** gate door, stand on the threshold facing north and press A. This enters the original 9×9 boss-room layout in a separate interior at the same elevation (−4), so old Dungeon tiles/builds are not regenerated. To leave, stand just inside the south doorway, face south and press A. Face the statue and tap A three times. The Knight starts with 5000 HP, breaks armour at ≤2500 HP, rotates between walk/dash/fire modes, and leaves 15–25 shards plus one Obsidian Heart for the last hitter. Last player leaving or dying in the room returns the Knight to its statue at remaining health. A disconnected guest’s inventory is never reassigned. Closing a running singleplayer game is a pause (the exact encounter resumes).

A game playable on two screens is not identical to the desktop: four live fire projectiles, four substeps per game action, tile-step movement, contact cooldown and last-hit-only loot instead of score/item drops per present player. No ranged player weapons, Java per-pixel collision, achievements or full world/late-game content parity is claimed. The encounter runs through shared domain code native and WASM; no requirement for working online world storage. Shards and heart are collectible; their downstream crafting uses are not complete.

- `python arclet/tests/knight_studio.py /path/to/simulator`: real Mono + Color, fixture is **post-Wizard Dungeon arrival with gem swords**. Enter the arena via ordinary controls, wake and kill the full-health Knight, return after each respawn, close/reopen mid-run and confirm durable reward. A separate native fixture covers charge, projectiles and dash; the controller run alone does not document every attack mode.
- `python arclet/tests/native_build.py knight_test`: two players, shared touches, projected fire and dash, persisted wounds, malformed image, duplicate last hit and reconnect.
- `python arclet/tests/parity.py`: compare actual Java KnightStatue.interact and ObsidianKnight.doHurt against the shared native functions, plus earlier pairs. Wire/snapshot 8 reads earlier versions 1–7. On Mono and Color an unmodified v7 slot remains byte-for-byte unchanged on open and retains items and edits on first v8 save.


### Changed-tile budget (wire 9)
On a new map, the handcrafted spawn, cave stair landings and dungeon lock are now immutable seed-derived terrain until the player changes them. Previously 105 of 192 edit records on the checked seeds were used before the first move: 87 left for the player. New maps start with **all 192 records free**, with the same geometry. An existing v1–8 map keeps its explicit-edit layout, including any moved/removed structures; reading does not overwrite its save or silently reset old terrain. Existing unchanged stair links work even after the 192nd edit. This does **not** make edits unlimited, shrink the preallocated OS save slot, or claim a measured device FPS/RAM improvement.

`python arclet/tests/landmarks.py` compares 32,400 materialized tile bytes (12 seeds, six layers, envelope containing all starting structures) against the reference captured from `ef0866bd`. `python arclet/tests/native_build.py landmark_test` tests all 192 edits, prior edits winning over the seed and absence of implicit landmarks in old saves. `save_upgrade.py` also verifies that a real live v8 save keeps its previous terrain and inventory on Mono and Color.

### Wearable armour
Craft leather armour from ten leather at a workbench, or iron/gold/gem armour from ten iron, ten gold or 65 gems at the anvil. Choose the armour in the bag to equip it; a second piece cannot replace one still worn. The HUD shows remaining armour points. Protection, wear, buffered damage and the cooldown are per player, and persist over save/reopen and reconnect. Contact from roaming enemies, Air Wizard sparks and Obsidian Knight attacks use the same damage rule. Damage overflow when armour breaks is applied to HP. Snake armour remains unavailable (no snakes/scales in this port). The port advances four cooldown ticks per action rather than sixty desktop ticks per second; there is no death chest or Java-equivalent knockback on players.

`python arclet/tests/armor_studio.py /path/to/simulator` exercises both actual displays: a fixture with ten leather, workbench and an ordinary hostile (no equipped armour) crafts, equips, restarts and takes two contacts. `native_build.py armor_test` tests two independent inventories, damage accumulation and breakage, duplicate command and reconnect. Functional parity for `ArmorItem.interactOn` uses its actual Java delegates for stamina and item consumption; the complete Java `Player.doHurt` is not counted as a passing pair. Wire 10 reads saves 1–9.

### Fixture-free survival regression
`python arclet/tests/survival_studio.py /path/to/simulator` starts each profile with **no slot, resources, pre-built stations, injected ore or altered HP**. The planner only chooses legal inputs using terrain queries. The tested route harvests wood/stone/coal, builds a workbench/furnace, tunnels for 30 naturally generated iron ore below the surface, smelts ten ingots, builds an anvil and crafts an iron pickaxe. The 941 button presses include all real inventory/crafting interactions and a restart between phases. The saved world, actors, items, durability and random state match the expected complete serialized snapshot, not just a success screenshot.

Add `--bosses` for the complete two-boss route on the same naturally generated seed (256). Across 3,909 ordinary controller presses the run mined 166 gems, crafted and equipped gem armour, made a gem pick and sword, defeated the 2,000-HP Air Wizard, and opened the Dungeon. After five returns to the Obsidian Knight it earned 23 shards and one heart; the player used the heart from the bag to reach a permanent 15 HP ceiling. Studio closed and reopened each active boss fight; the final fixed-size save, including its unused zero-filled tail, is checked byte for byte on both displays. This establishes that **this seed and route** are beatable from no items. It does not show general balance, performance on physical boards, or parity with every desktop rule.

### Obsidian Heart and long-save test
Use the Obsidian Heart from the bag to add five to both current health and the regeneration ceiling. Upgrades belong to the player who uses the heart, not the world, even in co-op. At 30 maximum HP, a further use is rejected without consuming anything. Respawn starts at the base 10 HP, retaining the earned ceiling. The current campaign awards one Knight heart; repeated boss summoning is not implemented. Wire 11 reuses high bits in the actor health byte and reads every prior local format; it does not enlarge the save or accept mismatched live clients.

On the previous wire-11 build, the long-save test made **six actual controller runs**: three different seeds (256, 65793, 131330), on both displays, no initial saves or items. At 7,434, 6,542 and 7,777 buttons respectively, each map had 192 mined tiles; a 193rd unmodified rock was refused before consuming wear or producing loot. Restarted before and at the cap; the entire persisted image and the other save slots remained unchanged. This confirmed the original fixed ceiling. The next checkpoint raises it; the new results are below.

### Compact harvest patches (schema 12)
After the first 64 explicit changes, mining/felling on a previously unmodified tile prefers an 8×8 patch. Each patch stores one layer, region and legal resulting ground type, with one bit per changed cell. Existing explicit edits, constructed objects, and farm/chest anchors keep their coordinates, indices and precedence; construction on cleared ground works via the ordinary override. Non-clustered harvests fall back to the explicit pool when a new patch does not fit. There are still finite limits: 192 arbitrary edits, 32 patches, three chests and eight farm plots. This is **not unlimited disk paging**. A full pool refuses a new unrepresentable location before loot, wear, or a save change; other already represented regions can remain usable.

`python arclet/tests/capacity_studio.py SIM` mined naturally occurring rock from three different empty slots on both Mono and Color. The first refusal on these actual routes moved from 192 blocks to **850, 1,034 and 819** respectively (32,876, 48,605 and 32,833 controller presses). Each run restarted mid-route, restarted at refusal, checked its entire final snapshot, and verified the other slots remained intact. The packed maximum case in the codec test is **2,714 of 2,816 bytes**, including 192 explicit edits, all 32 patches, four loaded inventories, tool wear, full chests/crops and active boss. 2,240 is a theoretical cell capacity under full dense occupancy, not a guaranteed number of arbitrary building edits.

- `python arclet/tests/full_save_upgrade.py SIM`: a genuine previous 192-stone v11 save opens byte-identically on both displays; after 26 ordinary controls its 193rd stone is durable, preserving all prior explicit records. Schema 12 also reads earlier saves. Same version is required for live peers.
- `python arclet/tests/nearby_studio.py SIM --players 4 --terrain`: a deliberately populated 2,240-cell fixture, four separate mixed Mono/Color Studio processes; the two-step path blocked by the original tree is passable to all four seats after receiving the full fragmented snapshot. Not a physical ESP-NOW test.
- `python arclet/tests/native_build.py terrain_test chest_test`: negative coordinates, tile precedence, both capacity boundaries, complete snapshot, invalid duplicate/overlapping/empty patches and worst legal wire budget.

### Sheep, shears and the loom
White sheep now appear as a surface passive mob. Forge shears from 4 iron at an anvil. Face a woolly sheep and press A to clip 1–3 white wool and use one point of tool durability; clipping state is shared, so the second player cannot collect the same fleece. Bare sheep regrow fleece by grazing grass into dirt. Their normal-difficulty death drops beef and, only if not already clipped, a separate roll of wool. Other sheep colors and the full desktop passive-AI tick are not ported. Grazing uses a deterministic coordinate/turn roll, not desktop clock timing.

Make a loom from 10 wood and 5 white wool at a workbench, place it from the bag, and stand next to it to make 2 string from 1 wool (or 1 white wool from 3 string). `wool_studio.py SIM` starts with materials from previous play (5 wool, 4 iron, 10 wood), stations and one live penned sheep; no shears, loom or string are injected. Both displays clip, save/reopen with the fleece gone, kill the clipped sheep, build and place the loom, then spin the new wool. Separate multiplayer-rule tests cover two players trying to clip at once. The Java comparison covers shears, other tools and empty hands, not dye inputs, and consequently does **not** count Sheep.interact as fully paired. Wire 13 can open wire-12 and older worlds.

### Rebuilding the Obsidian Knight statue
After a Knight victory you can earn another attempt, rather than permanently losing the way to earn extra hearts. At the workbench, make an enchanter (5 wood, 2 string and 10 lapis). At the placed enchanter make the Obsidian Poppet (10 gold, 10 gems, 5 lapis and 15 shards). Use it in the central 7×7 Obsidian Hall **after** the previous Knight/statue is gone. It consumes one poppet and charges up to 2 stamina, following the original stamina rule, and restores a 5,000-HP statue at the center. A second player's simultaneous use cannot duplicate the statue or spend their ingredients. The Air Totem is not included in this checkpoint.

`python arclet/tests/enchant_studio.py SIM` starts with **both bosses previously beaten**, an existing workbench and exact recipe materials, not a crafted workstation or summoning item. It crafts each from scratch, rejects a surface summon, enters the dungeon using the normal stairs, restores and taps the new statue, and reopens its save on Mono and Color. `python arclet/tests/native_build.py summon_test` tests two players using their poppets, stale retries and rejection when exhausted. The full fresh two-boss campaign remains independent of this fixture. Old wire-13 saves migrate on the next change, not merely by opening them. The pinned Java comparison covers 960 normal-mode poppet inputs (bounds, wrong level, existing statue or active Knight, stamina and item costs). This subset is not counted as a complete paired SummonItem function.

### Daylight and protected camps
The surface now has dawn, day, dusk and night. In the first day of a new world no hostile mobs spawn above ground. From the second night onwards they can appear on the surface; underground remains dangerous throughout the day. A placed torch stops new hostile spawns in the seven-by-seven square around it, only on that layer. Existing mobs aren't killed or repelled. Lanterns aren't implemented. World time is derived from the shared, saved turn: one handheld day takes 360 actions rather than 64,800 desktop video ticks. The phase boundaries/wrap are checked against the pinned Java updater, and the surface HUD shows the phase and day. Offline, Nearby and the WASM authority calculate the same phase without depending on wall-clock time.

### Local recovery points
In **Singleplayer → Local worlds**, highlight a slot and press **Right**. “Make checkpoint” copies its latest saved world and inventory into a separate recovery point. Continue playing normally: autosave never overwrites that point. “Restore checkpoint” asks for confirmation before replacing **only the highlighted local world**. Replacing a previous checkpoint also asks first; B cancels. No online world or other slot is involved. Recovery remains available from the slot list even if the primary world cannot be opened.

Checkpoints include the complete serialized world (not just some items), a format version, slot identifier, byte count and CRC32 for accidental damage. Before writing over anything, the game checks the checksum when reading a checkpoint and validates the whole snapshot. A corrupt primary cannot overwrite a valid checkpoint. Neither operation claims off-device backup or protection if the entire storage medium fails. `python arclet/tests/checkpoint_studio.py SIM` verifies through both real SDK profile UIs, including refusing damaged/wrong-slot backup and restoring a damaged disposable primary.

### Bows and arrows

Make a wood or stone-tier bow at the workbench, or an iron, gold or gem bow at an anvil. The workbench makes three arrows from two wood and two stone. In the bag choose a bow to equip it; close the bag and press A to shoot in the direction you face. While its arrow is in flight, A advances it without spending another arrow. Choose the same bow in the bag to stow it and use A for ordinary interactions again. Each shot uses one arrow and one durability. One point of stamina is spent and one must remain for a normal shot. Fresh spare bows take over when a worn bow of their tier breaks.

Each player has one persisted in-flight arrow, visible to nearby players. The arrow advances on its owner's actions, including movement, not on other players' inputs or on an idle render frame. One impact credits the shooter's inventory, never another actor's. A shot stops at the first mob/wall, on changing layers or after 24 simulation steps. These bounded tile collisions, no friendly fire, and owner-turn flight are handheld adaptations, **not** identical to desktop 60 Hz per-pixel arrow simulation. The Obsidian Knight in its first, armored phase blocks arrows; its broken armor and Air Wizard can be hit.

- `python arclet/tests/ranged_studio.py SIM`: a bench, crafting materials and a 1-HP slime (no bow, arrows or loot at start); both profiles craft three arrows and their bow, equip, fire, close the app mid-flight and resume to exactly one hit/drop. Final saves match byte for byte.
- `python arclet/tests/nearby_studio.py SIM --players 4 --bow`: four actual mixed Mono/Color Studio processes; a host with a bow fires, three guests move, the host receives the only loot. This uses Studio's Nearby transport, not physical ESP-NOW.
- `python arclet/tests/native_build.py ranged_test chest_test`: actor rejoin, replay refusal, armor block, last-use bow, no ammo, bounds and full snapshots. Wire 15 reads v14 saves without changes on open; playing resaves in the new format. The full tested payload including four simultaneous arrows is 2,938 of 3,072 bytes.
- The two new upstream function pairs test the real Mob and ObsidianKnight damage filters with identical arguments, returned damage, and attacker's removal flag. Existing recipe comparison includes all six new recipes. The whole upstream Player.attack and Arrow.tick functions are **not** claimed as matched. No public release, live cloud test or physical board test.

### Skeleton archers (wire 16)
A new hostile spawn type is a normal-difficulty level-one skeleton (12 HP). It closes to firing distance, aims along a cardinal axis at the nearest joined player on its layer, and fires visible arrows. Dodge sideways or step behind a wall. It drops arrows plus bones, or rarely an Antidious book; the book is collectible only. Shots use armor and invulnerability, survive a save/reopen, and do not belong to whichever controller happens to advance time. Existing saves gain no free items or enemies.

This is not desktop AI parity: four eligible timer steps per native action, bounded two hostile projectiles per world, no wall penetration or friendly fire, an action-driven tick and tile-sized hitboxes. There are no higher-level skeletons, wandering animation simulation, or desktop score/drop entities. The Java comparison covers the actual skeleton cooldown and loot branches (including all difficulty weights), not inherited AI or scoring. Those functions remain marked partial.

- `python arclet/tests/skeleton_studio.py SIM`: a disclosed adjacent skeleton encounter on Mono and Color; both reopen in flight and take one hit with identical final saves.
- `python arclet/tests/nearby_studio.py SIM --players 4 --skeleton`: a real mixed Nearby Studio room, not physical ESP-NOW. Three guests advance a host-bound arrow; only the idle host loses HP.
- `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --skeleton`: starts from a fresh unmodified world and four empty inventories. The native oracle finds ordinary controller inputs to a naturally spawned skeleton that injures a nonacting player. The official Studio WASM host must produce the same entire snapshot and reject the replay. No production service, fixtures or hardware needed.
- `python arclet/tests/native_build.py skeleton_test chest_test`: joined target selection, layer/range boundaries, walls, in-flight persistence, no duplicate damage or loot, malformed sections and maximum payload (2,987/3,072 B with two hostile and four player arrows).

### Fishing and cooking
Use a workbench to craft a wood, iron, gold or gem fishing rod with the original recipe. Face a water tile from the shore, then choose the rod in your bag. A waits while the line is out; moving reels it in empty. A rod gains wear when you actually cast; when it breaks, a spare starts fresh. A save, a local restore point or a multiplayer rejoin preserves its wear and the waiting angler's own countdown. Four source fishing ticks elapse per action **by that angler**, not per rendered frame, wall-clock second or guest action. Cooking raw fish in an oven increases its food value from one to three hunger points.

The four tables and tier chances are generated from the pinned Java source and its loot files: fish, junk, tools and rare catches. All 25 source item rewards have stable inventory IDs; the escaped-fish message awards nothing. Owning a rare book isn't a claim that the desktop book reader is ported. Fish credit goes directly to the angler rather than spawning a desktop ground entity; no online achievement is advertised. `tests/fishing_pairs.py` compares the actual Java `Player.goFishing` method and RNG calls across 8,192 controlled inputs in addition to rod rules. `python arclet/tests/fishing_studio.py SIM` crafts, casts, cold-reopens the cast, catches, cooks and eats through the Mono and Color controller paths. `python arclet/tests/nearby_studio.py SIM --players 4 --fishing` starts with a line already out near its bite in the host's world and checks independent guest turns and sole ownership of the catch. These Studio tests are not physical radio tests.

Wire 17 preserves all old item IDs and the v16 skeleton arrows. The maximum tested snapshot is 3,207/3,584 bytes with four simultaneously equipped and worn player kits (including rods), four player arrows, two hostile arrows and populated terrain/chests. The Studio migration regression `tests/active_arrow_upgrade.py` opens an actual v16 saved arrow in flight on both displays, verifies that opening never writes it, and continues the attack after the first real input. The vendored full v11 slot regression still preserves all 192 previous tile records.
