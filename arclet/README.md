# Minicraft+ for Arclet (playable development port)

Upstream: [Minicraft+ main at 65420db4](https://github.com/MinicraftPlus/minicraft-plus-revived/tree/65420db46b8a32fdc81182d1eb7468e959051671). The original Java game, artwork, credits and license remain in the fork. This is native C++17 for the Arclet game ABI; **not a Java wrapper or a complete recreation of desktop Minicraft+**.

New seeded worlds can use [optional shared death chests](RECOVERY.md).

## World files and time

Start a fresh world for this build. The local file format changed during development. Older slots are rejected and left untouched. All peers and the server must use protocol 29. Body versions 29–32 carry world state. Version 33 wraps one of those bodies with four packed pixel offsets. A directional command carries one to three pixel steps. Zero still denotes a whole tile for test and legacy command producers.

The single-player loop accumulates 60 simulation ticks per second of live play from elapsed milliseconds. The 20 FPS display and user commands do not drive the world clock. Nearby advances once on the host. A 10 Hz WASM tick advances the same session by six ticks. The world day lasts 64,800 ticks. Combat still advances in batches of four ticks. Farm and sapling updates now use ten pixel-offset samples per player on each live tick. The scheduler comparison covers the clock and day boundaries. Individual AI, vitality and farming rules still need full Java parity.

Each installed local world uses one profile-scoped file through the SDK named saves API. A two-byte little-endian length and session body precede a stream of variable-length cell records and a slot-bound CRC32. Small worlds can keep everything in the body. Under pressure, the writer merges resident changes with old records by location, keeping the prior file until the SDK commits the replacement. Checkpoints include the entire stream. Save time and cache misses still scale with file size. Allow free space for the replacement file.

Mono and Color share the same world data. A 24 by 16 tile window supplies the visible edits. The RAM working set holds 192 direct edits, 32 terrain masks, five detailed chests, 84 plots and 16 active mobs. A temporary Run session has no file backing.

Distant mobs use signed 64 by 64 chunk coordinates and a local tile index in the same file. On a committed page change, nearby mobs return to available slots and distant mobs move to disk. A lit creeper stays active. Hurt and skeleton cooldowns advance by the accumulated live time on each occupied floor. Distant pathfinding, random wandering and combat are not simulated on disk. Farm sampling follows the Java coordinate calculation for matching draws. The native random sequence remains independent. Map reads still scan a sequential stream.

Nearby hosts load the union of the players' interaction areas. A complete world no longer has to fit in a network snapshot. Region frames carry the 20 by 12 visible slice for each connected character, including across chunk boundaries. Actor data, resident mobs and all slices share one revision. Guests wait for the full frame before switching. Very dense disjoint interaction areas can still exhaust the shared working set. Online WASM rooms supply generated terrain through the same protocol and remain temporary. They do not acquire a console's local saves.

## Achievements and menus

The SDK infers the awards service from the 15 declarations in game.json. Only the local player's earned flags reach the platform API. The platform owns persistence and synchronization. A file import does not unlock awards. Lava and demolition events still lack matching gameplay hooks. See the [Java screen comparison](docs/menu-audit.md) for the remaining gaps. The in-game list shows unlocks recorded on this profile since the viewer was added. It cannot query previous or remote platform progress.

Press Right on the title screen for Multiplayer. Options stores coordinates, menu sound, periodic solo autosave, its interval (10 or 30 seconds at 20 fps) and the gameplay A/B mapping per profile. Controls shows the bindings. Menu confirmation stays on A. Skins previews the four built-in appearances. Confirm with A to save the profile selection and earn Fashion Show. B cancels. In Help, use Left and Right to turn pages. Instructions contains the original desktop bindings.

On Arclet, hold the D-pad to move. A uses the equipped item. B opens crafting. From crafting, Right opens the bag and Left pauses. **Save Game** writes the current persistent solo world and resumes play. **Main Menu** opens with Cancel selected. Quit without saving discards changes since the last write. It cannot undo autosaves or already committed terrain pages.

See [resource licenses](docs/resource-licenses.md) for attribution and pack contents. Keep resources.bin alongside the Studio simulator. The SDK packages menu.bin with the device build.

Run these from the arclet directory with the matching SDK, Studio simulator and server module.

```sh
python tests/chunk_pairs.py
python tests/achievement_pairs.py
python tests/world_files.py "$SDK" "$SIM" --nearby
python tests/menu_audit.py "$SIM" "$(mktemp -d)"
python tests/menu_pairs.py "$SIM"
python tests/checkpoint_studio.py "$SIM"
python tests/profiles.py "$SIM"
python tests/walk_studio.py "$SIM"
python tests/nearby_studio.py "$SIM"
python tests/wasm_session.py "$STUDIO" build/minicraft-plus.server.wasm --walk
python tests/sapling_wasm.py "$STUDIO" build/minicraft-plus.server.wasm
python tests/parity.py
```

Earlier version-specific notes below describe their original builds. Use the file and timing rules above for current builds.

## Gameplay acceptance

See [required evidence and commands](ACCEPTANCE.md). The full comparison must fail while any gameplay declaration is unresolved. A successful build or replay alone cannot establish equivalence.

## Play / build

Open **`arclet/`** in Arclet Studio, not the Java project root. Use SDK Manager and SDK 0.2.11 with the Xtensa and WASM toolchains. Run from the repository root:

```sh
python -m pip install Pillow
arclet sdk install 0.2.11
python arclet/tools/prepare.py build       # regenerate sprites/rule tables, then native .arc and server WASM
python arclet/tools/prepare.py bundle      # reproducible .arcb source package
arclet-studio sim arclet --display mono --window
arclet-studio sim arclet --display color --window
```

Update the firmware on the board and in the virtual console separately. Older emulator images without Online 1.1 reject this package before the game starts.

**Run** over USB uses a temporary session. When saves are unavailable, Play asks before starting a disposable world. **Install** and launch from the library for persistent worlds and local hosting.

The console package is `arclet/build/minicraft-plus.arc` (tested on Arclet OS 0.2.30). The separate server module is `arclet/build/minicraft-plus.server.wasm`. Keep both outputs from the same build. SDK 0.2.1 embedded the server in the console package and rejected modules over 64 KiB.

With a saved checkout but no Python imaging package, the pinned generated headers already work for **standard Studio Build/Run**. To refresh after changing source art, use the project build command above. The source bundle alone can be built with the SDK's standard build action; original-art regeneration requires the full fork. Use a developer/test key offline; no production signing or Store upload is needed.

- **Play** opens generation directly on an empty profile. Otherwise choose **Load World** or **New World**. Press Right on a saved world to rename, copy, delete or manage a checkpoint. Deletion includes the checkpoint and defaults to Cancel. A copy has its own file and starts without a checkpoint.
- Choose a name, seed, theme, terrain type, villages and death chest. Up from the first row jumps to Create. In the D-pad keyboard, A selects a key, `#` accepts, `<` erases, `_` inserts a space in a name and B cancels. Leave the seed empty for a random world.
- **Left** at the title opens the three quick slots. **A** on an empty slot creates a classic map; **Left** chooses a seeded v2 world, **Right** a seeded v3 world with finite surface villages. Both open the 16-digit hexadecimal editor. Face a natural chest and press **A** to see its quantities; **A** takes one selected item. An emptied natural chest stays empty and does not occupy a player-made chest slot. See [Seeded worlds](INITIAL-WORLDS.md) for what matches upstream and where the world extends. Existing maps retain their own generator.
- Hold the D-pad to walk. Each simulation step moves one logical pixel within a 16-unit tile. The camera follows the player, with two world pixels per Mono display pixel. Movement checks both edges of the leading side against terrain. The legacy action clock advances once per 16 movement attempts.
- D-pad: move or turn toward an obstacle. A: harvest/attack, use stairs or a door. B: crafting/bag, or close. Up/down selects. Crafting shows personal and nearby station recipes with craftable entries first on opening. A crafts. Right shows owned items. A equips and returns to play, then A uses the item. Opening crafting stows it. Use Start or Up+B in either list to find a name. Enter up to 22 characters. Press B+Left or B+Right together to cycle through matches. Up+B reopens the current query. B in the keyboard cancels the edit.
- The bag holds 27 ordered slots. Stackable items fill matching slots up to 100. Tools have individual wear. In the bag press **Right** on a slot, then select **Drop one** or **Drop stack** with Up/Down and A. B cancels. In play press **A+B** together to open the same choices for the held item. A matching pickup tops up the hand first. A craft that runs out of bag space drops each remaining product separately.
- Equip the desired tool first. An axe in a bag slot does not accelerate chopping. Tree and mining drops appear at the harvested tile. After 30 active ticks walk into contact to collect them. Other players on that floor can collect them too. Lifetime is 600–669 ticks. Terrain blocks the throw independently on each axis.
- The handheld shares 192 live floor items and 32 deferred loot batches across players. Deferred batches are saved with their origin and released as space becomes available. Manual drops and crafts that would exceed live capacity are refused before spending. Harvest reserves space first. When space is critically low, automatic rewards reserve their maximum possible stack count before the action. Collect loose items or free bag slots if an action stalls. Deferred items start their flight and lifetime when released.
- A single bucket changes contents in hand. With multiple buckets the remaining stack stays equipped and the changed bucket enters the bag or drops if full. Dropping an active fishing rod cancels the cast.
- In a classic quick slot walk one tile down from spawn, then press A facing the tree until it drops wood. Wait for the pickup delay, step through the wood and open crafting. Choose **plank** to make two planks from one wood.
- In classic maps the stairs two tiles right of spawn lead to iron; a short cleared passage there leads to gold, then a second passage to the gem/lava layer. Walk back along the same stairs. Existing saves are not rewritten. These guaranteed starter paths are a handheld adaptation, not upstream staircase-seed parity. D-pad facing blocked terrain + A mines; a pickaxe is needed for ore. Sky stairs lead to the Air Wizard; defeating it opens the deeper Dungeon route to the Obsidian Knight.
- Local saves include position/depth, inventory, terrain edits, mobs and RNG. Exiting and restarting reloads them; game IDs/save namespace are shared on both displays. These are **not desktop Java saves**.

## Displays / assets

See [ARCHITECTURE.md](ARCHITECTURE.md) for the shared domain, native composition root and adapters. Drawing and HUD use Arclet SDK `ArcSprite`, `gfx`, and `game_ui` (no upstream Sprite/Rectangle/Screen renderer). Mono renders 8px sprites on a native 128×64 canvas. Mono uses dedicated 8×8 masks in `tools/mono_art.py`, with dark outlines around foreground objects and sparse ground marks anchored to the map. Every visual change requires [simultaneous Mono and Color review](ACCEPTANCE.md#simultaneous-mono-and-color-review). Color keeps the original 16px artwork with exact RGB565-quantized colors on a 160×120 logical canvas (2× on the Studio 320×240 panel). Assets are generated into separate headers, never over the upstream PNGs. Only the sprites used by this port are built; the untouched originals remain in the upstream tree.

## What matches, and what does not

The classic generator calculates pinned upstream's 3D OpenSimplex noise on demand instead of retaining the desktop heap's full noise planes. It uses surface, river/bank, forest, desert, rock and multiple cave biome formulas. To ensure safe, reproducible spawning, this port adds a landing/stair link and substitutes a seeded coordinate roll for upstream's wall-clock stair roll. **Same Java seed does not guarantee the same world or save.** Flowers retain their subtype in the generation result but currently share artwork. Tile view is cached; crossing a cache boundary does not change the terrain.

The catalog has 207 item IDs. Recipe coverage checks ingredients, quantities, station and output. It does not imply every ingredient is obtainable or every output has its complete Java interaction.

Equip Book or Antidious and press the action button to read. Left and Right turn pages. B closes the book. Use an equipped item facing the target to place building materials, doors, beds, plants and furniture, dye a sheep or water a crop. Refill the can at water. Place TNT and interact again to light the fuse. Clothing, active potion timers and watering can contents survive a save. The Totem of Air can summon another Air Wizard in the sky without locking the dungeon again. Use matching game builds for multiplayer and saves with these features. See ACCEPTANCE.md for paired cases and remaining differences.


Currently playable: exploration, harvesting, 195 recipes from the pinned Java lists, workbench/furnace/anvil/oven/loom/enchanter/dye vat gates, iron/gold smelting, crafting wood/rock/iron/gold/gem tools and equipping armour, resource placement, doors, three cave depths, basic hostile/passive mobs, combat, hunting, wheat farming, shared chests, Sky/Dungeon, two bosses, and persistent terrain edits. Cheats, individually selectable partially worn tools of the same type, full hunger/stamina timing, complete inventory stacks/overflow, entity/stat variants, the rest of the crops, furniture, quests, boss behaviors, complete multiplayer and desktop-equivalent win progression are **not** complete. Current limits: 5 active mobs, 192 arbitrary edits plus 32 compact 8×8 harvest patches (see the measured capacity below), tile-coordinate range ±32,000; a full applicable edit pool refuses an unrepresentable new edit rather than overwriting old ones. Attacks/movement advance simplified world time, not the desktop 60Hz simulation. Color/Mono FPS on physical hardware is not measured.

## Verify

```sh
python arclet/tools/prepare.py check             # detect stale assets or generated rules
python arclet/tests/assets_test.py               # frame boundaries, masks, palette
python arclet/tests/parity.py                    # strict Java/native acceptance, including movement
python arclet/tests/native_build.py             # game, progression, co-op and persistence
python arclet/tests/architecture.py
python arclet/tests/profiles.py PATH/TO/STUDIO_GAME_SIMULATOR
python arclet/tests/depth_studio.py PATH/TO/STUDIO_GAME_SIMULATOR   # new slot, descend, reopen, return
```

`parity.py` needs JDK 17+ (the compiler module), C++17 and Python/Pillow. It parses the pinned Java client source **before** checking the inventory, compiles upstream code, feeds the same serialized inputs/states to native functions, and checks return values plus relevant mutations. The separate `mechanics.py` harness compiles unmodified selected Java method bodies with controlled clock/RNG and recording level/inventory/platform boundaries. It does not claim the whole Java client ran. Numeric climate results compare exactly after lossless widening for serialization. Inventory, tile/data, loot events, health/cooldown and knockback also compare exactly within their tested domains. Missing expected pairs or inventory drift fail the command. Regeneration is a separate explicit `--inventory` action.

See [parity-inventory.tsv](tests/parity-inventory.tsv) for **each in-scope** Java declaration, native counterpart, evidence key and status, and [parity-excluded.tsv](tests/parity-excluded.tsv) for the separate **SDK replacements** and other out-of-scope declarations. The denominator is conservative: named methods/constructors from the single-player Java client, including missing mechanics. It is not a percentage of playable content. Camera, sprite timing, input decisions and save/load meaning are *not* waived with the SDK drawing/storage APIs. A passing pair establishes only the listed input domain, not all inputs; native save compatibility and full-platform behavior are separate tests.

The Studio scenario boots fresh Mono/Color, walks, harvests, crafts, switches bag tab, quits and relaunches. It verifies exact player state, visible canvas/colors and the reloaded frame. A host simulation is **not** a physical-device/QEMU performance result. No production release or Store upload.


## World menus and co-op

Play lists all local world files. Nearby hosts can use **All saved worlds** after the three quick slots. Joining never copies another host’s world over one of yours. A nearby host can reopen its changed local map in Play. Online is separate: own-world list/create via the future service adapter currently says **Cloud not connected**, not “no worlds”. A private temporary practice room is explicitly nonpersistent; entering its code uses official Arclet Universal Sessions. No production service or credentials are substituted.

Four real Studio clients (two Mono, two Color) have joined, readied and played through the official nearby loopback transport. One shared tree generated one player's wood, the same player crafted planks, and all four connected seats moved. This does not demonstrate physical ESP-NOW or a deployed Development world. Studio nearby cannot admit new radio peers into an already-started room. Each local world keeps its owner and up to three guest characters. Leaving a room, closing both games, playing solo, or making/restoring a checkpoint does not silently delete their bags. At a cold start the room has **no previous guest identities**. A new seat never proves it belongs to a returning player. If a character is reserved, the host sees the new participant’s P-number and may choose an empty profile, decline admission, or explicitly give them a previous character (A/B/C). The guest sees their temporary seat number; check it with the person you intend to admit. Granting a previous character takes a second confirmation and transfers its entire progress. Guests cannot select another guest's bag. With all three guest characters reserved, new peers are not given one by default. This is a local, human decision, not an account-authenticated reconnection. Data erased by older builds cannot be reconstructed.

`src/coop/`: shared 4-seat single-writer rules and fragmented snapshots. `server/coop.cpp`: actual import-free game WASM; `src/adapters/coop_client.h`: SDK transport/lobby implementation. `src/storage/cloud_worlds.h` / `src/storage/online_catalog.h`: owner-scoped game adapters for future trusted storage/catalog, explicitly unavailable in live builds. See [ONLINE-WORLDS.md](ONLINE-WORLDS.md). Publish immutable Storage bytes before CAS of the Database manifest; tile and awarded inventory become visible together. The test fake uses real files, fsync, a CAS lock, and a new process. It is not a cloud deployment.

Additional reproducible tests:

~~~sh
python arclet/tests/native_build.py coop_test cloud_worlds_test
python arclet/tests/wasm_session.py PATH/TO/ARCLET-STUDIO PATH/TO/server.wasm
python arclet/tests/nearby_studio.py PATH/TO/SIMULATOR --players 4
python arclet/tests/nearby_resume_studio.py PATH/TO/SIMULATOR
~~~

## Progression checkpoint

The survival loop now supports tree → workbench → wood pick → rock and coal → furnace → iron ingots → anvil → iron tools → deeper gold/gem progression. Tool tier and remaining durability affect the running game; each type has one active tool plus fresh spares. Auto-selection is a deliberate port/UI difference. Ore hardness and drops, tool durability, damage and attack bonus are checked against the pinned Java methods. Current function coverage: **64 / 1169**, 19,241 same-input rows, 800 SDK replacements and 80 non-client declarations separate. Full source-game parity, named saved hotbar slots, all recipes, all crop types, remaining endgame mechanics, live cloud worlds and physical timing are not established.

`tests/progression_test.cpp` uses real game rules from zero inventory on controlled deposits (not a natural-seed journey); `python arclet/tests/smelt_studio.py <simulator>` demonstrates actual controller selection, costs and saved outcome in both profiles from a declared mid-game fixture. Wire schema 2 persists tool wear; old 22-item, pre-metal saves are accepted and seed/owned resources are retained.

### Hunting and cooking

Pigs drop raw pork; cows drop leather and raw beef. At a workbench, craft an oven with 15 stone. Place it next to you and cook one portion with one coal. Raw meat restores one hunger, cooked pork or steak restores three (bounded by the player's hunger cap). This build uses normal difficulty. Creature movement and immediate pickup are handheld adaptations, not desktop AI or physics parity.

The controller regression `python arclet/tests/food_studio.py PATH/TO/SIMULATOR` kills each animal, cooks, eats and reopens the locally saved world on both profiles from a disclosed mid-game fixture. `tools/recipe_ids.txt` freezes existing recipe numbers used in multiplayer commands, independently of upstream source declaration order. Append new IDs; never insert ahead of published ones.

### Shared chests

A workbench crafts one chest from 20 wood. Place it from the bag, face it and press A. Left = deposit, right = withdraw; select an item and press A to move one. Three chests of twelve stacks per world; a full chest or bag refuses rather than consuming the item. Item wear travels with a deposited tool. Each partly worn copy occupies its own slot. Chest transfer by item type takes the matching held copy first, then the first matching bag slot. These are explicit handheld limits.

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

Arclet advances four boss subticks per simulation batch, caps the spark pool at six, quantizes movement without a floating-point library, and tracks the acting player rather than running desktop continuous nearest-player AI. Knockback, contact and reward distribution are not full Java parity. `tests/wizard_studio.py` performs a 251-command fight from spawn on both displays using three gem swords and a gem pick (the **only** starting fixture). Restart halfway and after victory. `tests/native_build.py wizard_test` tests phase boundaries and competing seats; `tests/parity.py` includes the actual three-level Java doHurt chain. At this checkpoint the live wire/snapshot schema was 5 (reading schemas 1–4). No live cloud or physical-radio claim.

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
Use the Obsidian Heart from the bag to add five to both current health and the regeneration ceiling. Upgrades belong to the player who uses the heart, not the world, even in co-op. At 30 maximum HP, a further use is rejected without consuming anything. Respawn starts at the base 10 HP, retaining the earned ceiling. The first Knight victory awards one heart; later checkpoints add repeated summoning through the Enchanter (below). Wire 11 reuses high bits in the actor health byte and reads every prior local format; it does not enlarge the save or accept mismatched live clients.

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
In **Play → Load World**, highlight a world, press **Right** and choose **Checkpoint**. “Make checkpoint” copies its latest saved world and inventory into a separate recovery point. Continue playing normally: autosave never overwrites that point. “Restore checkpoint” asks for confirmation before replacing **only the highlighted local world**. Replacing a previous checkpoint also asks first; B cancels. No online world or other slot is involved. Recovery remains available from the slot list even if the primary world cannot be opened.

Checkpoints copy the entire file. The game verifies a slot-bound CRC32 before copying in either direction. A corrupt primary cannot overwrite a valid checkpoint. Neither operation claims off-device backup or protection if the entire storage medium fails. `python arclet/tests/checkpoint_studio.py SIM` verifies through both real SDK profile UIs, including refusing damaged/wrong-slot backup and restoring a damaged disposable primary.

### Bows and arrows

Make a wood or stone-tier bow at the workbench, or an iron, gold or gem bow at an anvil. The workbench makes three arrows from two wood and two stone. In the bag choose a bow to equip it; close the bag and press A to shoot in the direction you face. While its arrow is in flight, A advances it without spending another arrow. Choose the same bow in the bag to stow it and use A for ordinary interactions again. Each shot uses one arrow and one durability. One point of stamina is spent and one must remain for a normal shot. Fresh spare bows take over when a worn bow of their tier breaks.

Each player has one persisted in-flight arrow, visible to nearby players. The arrow advances on the world clock, including movement, not on other players' inputs or on an idle render frame. One impact credits the shooter's inventory, never another actor's. A shot stops at the first mob/wall, on changing layers or after 24 simulation steps. These bounded tile collisions, no friendly fire, and owner-turn flight are handheld adaptations, **not** identical to desktop 60 Hz per-pixel arrow simulation. The Obsidian Knight in its first, armored phase blocks arrows; its broken armor and Air Wizard can be hit.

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

### White beds: make one, sleep, and set your home (wire 18)

At a **loom**, craft a white bed from 5 wood and 3 white wool. Place it from the bag, face it and press A. On the first day you can sleep from turn 225 of the 360-turn day. On subsequent days, the window stays open until (but not including) turn 45 in the morning. The HUD shows the turns remaining when it is too early. Sleeping sets your personal respawn to the **surface coordinates of the tile you stood on**, not the bed tile or a cave layer. If the surface tile is no longer spawnable, the port uses its bounded start-area fallback.

Solo sleep immediately advances to morning. In Nearby or a temporary runtime room, each joined player must interact with a bed. The HUD shows the ready count: press A again to withdraw; movement or another inventory/world action cancels your vote. Roster changes clear pending consent rather than letting an absent player decide. Players waiting for their friends remain on the map. When all currently joined players agree, the shared clock advances **once**, and everyone gets their own home coordinates. Opening the host save as a new party never resumes old votes. Independent guest account mapping between two separate Nearby rooms is not guaranteed; this does not add a cloud identity service.

The original desktop Bed.use unconditionally sets the single-player awake counter to zero. A four-user quorum is a deliberate port extension, not a purported desktop multiplayer rule. The game advances the clock directly without simulating an entire night's combat or production. Only the white wool/bed is available: the dye system was not ported. Old wire-17 saves are unchanged on open and gain no free bed or personal spawn.
- `python arclet/tests/sleep_studio.py SIM`: a loom, raw wood and wool, no bed. Both actual Mono/Color controller paths craft and place it, reject early sleep, save/reopen, sleep at dusk, reopen and show identical final state.
- `python arclet/tests/nearby_studio.py SIM --players 4 --beds`: four mixed Studio processes with a placed bed; the host withdraws and renews, and all four spawns are saved only after the final guest agrees. Studio loopback, not physical radio.
- `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --beds`: four players on the actual Studio WASM host with a fresh map/empty bags. Normal commands gather wood, hunt naturally spawned sheep for eight wool, make a workbench/loom/bed, and obtain unanimous sleep. Compare the entire resulting snapshot to native and replay the final input.
- `python arclet/tests/native_build.py sleep_test chest_test`: checks consent, duplicate input, disconnect/rejoin, early morning vs dusk, personal respawn including remote projectile deaths and unsafe-home fallback, corruption and bounded full snapshot. The 68 pinned Java Bed.checkCanSleep calls compare its return value and the presence and exact duration of its rejection notification; full Bed.use and Player.respawn parity are not claimed.

### Shovels, excavation, water and lava
Choose a shovel in the bag while facing the tile. Grass turns to dirt (one-in-five chance of grass seeds); the next dig makes a hole and yields dirt. Sand gives sand and leaves a hole. All five shovel tiers spend the appropriate stamina and durability. Grass seeds replant dirt. Sand or dirt fills a hole, water or lava. A player can step into a dug hole; this does not add unrestricted swimming in open water.
An anvil makes an empty bucket from five iron. Scoop water or lava, pour it into a hole or pour water directly on lava for obsidian. A stack of buckets exchanges exactly one bucket. Four sand plus one coal make glass in a furnace; three glass make a glass bottle. These bottles are items, not an implemented alchemy system.
Water/lava spread into randomly chosen directly adjacent holes; water turns neighbouring lava into raw obsidian. The rule reads only the cardinal neighbours, not diagonals. The port ticks one changed cell per action instead of ticking the whole Java world; old natural formations away from excavations are not simulated. The actual source ticks are differentially paired against every arrangement of four neighbours of dirt/hole/water/lava and all four direction draws.
`python arclet/tests/landscape_studio.py SIM` verifies the bag, craft menu, bucket/save/reopen, mixing, furnace and stepping into a hole on both profiles. `python arclet/tests/native_build.py landscape_test` tests contested scooping, replay, actual shoreline flooding, filling a flooded cell, and rejecting a full edit map before spending durability.

Wire 19 adds new tile and item IDs without resetting existing worlds. Both Studio profiles open real wire-18 saves without writing and preserve terrain and items on the next save. A populated four-player snapshot with eight new inventory entries per player was 3,300 of 3,584 bytes.

### Zombie loot and potato farming (wire 20)
Fight zombies for planting stock: each zombie drops cloth (1–3 on Normal) and rolls **independently** for an iron ingot (1/60), a green/red/blue outfit (1/40 for any outfit), and a potato (4/100). On this port loot goes directly to the player landing the killing hit; the three outfits are collectible, not wearable. Desktop ground-item physics, clothing changes, and kill/harvest score totals are not implemented.

Till grass or dirt with a wood hoe, then select a raw potato in the bag while facing the farmland. A raw potato plants rather than feeding you. Six original sprite stages show the growing crop on both displays. Uproot it early to recover one tuber; let it ripen for 2–4. Cook one potato at an adjacent oven to make one baked potato (+1 hunger). Wheat and potatoes share the existing field scheduler but only neighbours of the **same crop** count toward its crowding.

- `python arclet/tests/potato_studio.py SIM`: a weak zombie, hoe, and oven fixture, **no potato**. Kill, till, plant, harvest early, replant, cold-reopen while growing, harvest ripe, bake, and eat through both controllers; identical final saves.
- `python arclet/tests/nearby_studio.py SIM --players 4 --potato`: a competing mixed-display party gets one kill; only the second player receives the three drops. This is Studio Nearby, not physical ESP-NOW.
- `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --potato`: four players on the actual local WASM host; only the second acts, starting empty and hunting naturally spawned cave zombies. Compare the whole resulting snapshot to native and replay the killing input.
- `python arclet/tests/native_build.py potato_test chest_test`: conflicting harvests, replay, owner inventory, replant and bounded worst-case snapshot (3,340/3,584 bytes). The old item/tile ordinals are preserved; wire 19 slots open without modification and zero-initialize the new inventory entries.
- `python arclet/tests/parity.py`: 616 additional inputs compared to actual pinned Java `Zombie.die` / `CropTile.harvest`, including RNG call order and bounds, clothing colors, early/ripe drops, score requests and soil moisture. These are partial comparisons, **not two entire newly verified functions**. The pre-existing crop-growth, crafting, and food rule pairs also exercise behavior used by potatoes.
**Build a wood house.** Dig grass to dirt and dirt to a hole with a shovel from the bag. Place a plank over a hole, water or sky cloud. A wall or door needs that plank floor first. A wood fence instead takes solid ground and keeps what was underneath. Face a door and press A to open or close it; select an axe in the bag to remove the door without toggling it. A wooden wall needs repeated axe hits and drops 1–3 planks, not an intact wall. Removing a door or wall leaves its paid-for floor; removing the floor returns one plank and leaves a hole (cloud in the sky).

New fence/door/wall edits keep the substrate underneath in the existing ordered edit list. Rebuilding the same cell reuses its two entries; a full map refuses a new overlay without using the item. Existing saves without a recorded substrate can still open old doors but won't invent a floor or fence base when an axe is used.


### Slimes: hop, dodge and collect (wire 22)
A newly generated normal level-one slime has 2 HP. It rests, picks a direction and hops; when its target is in range (strictly under 50 source pixels), it pursues the nearest joined player on the same floor. Up to two cardinal tile steps visualize a jump rather than running the desktop pixel mover. The jumping sprite is the second frame of the upstream slime asset. Slimes outside the active 8-tile radius or without players on their floor freeze; their local movement noise never consumes combat/loot RNG. Contact respects the touched character's armor, invulnerability and personal respawn, even if a different player advanced the world. Normal-mode kills now give 1–3 slime to the killer, not a fixed one.

Wire 22 retains preexisting slime HP and adds a bounded hop phase/direction/wander timer. The source clock is clamped only when storing a resting timer below -10 (all such states are equally ready to launch). Level/terrain collisions, four source frames per game action, bounded active range, deterministic AI noise and cardinals are handheld adaptations. Score-mode loot is verified as a rule but the score mode, ground pickups and full inherited pixel-level AI are not advertised as implemented.
- `python arclet/tests/slime_studio.py SIM`: both controllers face an obstacle, watch the approach, quit mid-hop, reopen and take one contact hit. Also loads an actual wire-20 6-HP slime slot written by commit a4d9aca2, initially without modifying it.
- `python arclet/tests/nearby_studio.py SIM --players 4 --slime`: one player moves closer then stops; three others advance the room; the stationary player alone takes the hit (Studio radio emulation).
- `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --slime`: from four fresh characters, a natural slime contacts a stationary player during a different player's move, with a byte-for-byte native snapshot and no effect on replay.
- `python arclet/tests/native_build.py slime_test ranged_test chest_test` checks inactive/same-floor targets, clock corruption and snapshots filled with five slime states. `tests/parity.py` compares the actual Slime/MobAi random-walk methods, ordered RNG bounds, post-parent jump tick and death drop output; whole inherited tick/death are explicitly not counted.

### Creeper encounters (wire 23)
- On ordinary hostile layers the selection uses the pinned Java roll: Slime 0–40, Zombie 41–75, Creeper 76–84, Skeleton 85–99. The first-day/light gate still applies. The Dungeon keeps its existing substitute spawns, not a claim that its full upstream roster exists.
- A Creeper pursues a nearby joined player on its own floor. On contact it takes 60 source ticks to count down; fleeing the four-tile trigger square before the final tick defuses it. If somebody stays close it damages eligible nearby characters on that floor, then disappears. Killing an **unlit** Creeper awards the responsible player 1–3 Gunpowder on Normal; self-detonation and killing a lit one award none. Both display profiles use the original art. The countdown survives saving and reconnecting; wire 23 adds a species without increasing the wire22 payload.
- Port differences: movement is tile-based (four source ticks per accepted action, no desktop idle wander). The crater appears immediately, not via a desktop 18-frame animation; only ordinary terrain is modified. Chests/content, furniture, crops, stairs, adjacent landing tiles, durable progression structures and occupied walkable escape lanes are protected. A full edit store refuses the complete terrain batch rather than applying a partial crater. Environmental kills do not credit someone's inventory and are not desktop ground loot/score. No production service or physical boards are exercised.
- Run `python arclet/tests/native_build.py creeper_test`, `python arclet/tests/creeper_studio.py SIM`, `python arclet/tests/slime_studio.py SIM` (includes a real v22 mid-hop save), and `python arclet/tests/wasm_session.py STUDIO_DIR GAME.wasm --creeper`. The latter uses four fresh profiles with **no fixture injection**; ordinary controls cause a natural Creeper to hit a stationary party member, and byte-identical native/WASM state includes the crater. The seeded Studio case separately verifies cold reopen on both displays.
- `python arclet/tests/parity.py` executes the shipped Java contact, tick, and death methods with recorded damage/tile/loot outputs and controlled RNG. Its 1,216 comparisons cover the gameplay branches against a recording level, not full pixel movement, sound playback, or destructible furniture. These three entries remain *partial* in the inventory.


### Lanterns: carry light or protect a site
Craft the normal Lantern at a workbench or its iron/gold counterpart at an anvil. In **B → Bag**, use the lantern once to carry it. **A** places it on free ground; face a placed lamp with an empty hand and press **A** to carry it again. Select its entry in the Bag once more to stow it. Ingredients are the pinned recipes, including slime and smelted glass. An installed lamp occupies space but preserves the ground underneath.

In a cave or at night, each nearby player sees light from everyone carrying a lamp on the same floor. Only *installed* lamps suppress new hostile spawns, matching the desktop distinction; they do not kill enemies that have already spawned. Upstream radii are 9, 12 and 15. The native light mask is a tile approximation suitable for both displays, not the desktop compositor. Twelve installed lamps per world; reaching the limit leaves the carried lamp intact. Wire 24 retains old saves, and tracks separate hands for four players.

- `tests/survival_studio.py SIM --lamp`: starts with an empty slot, gathers resources, makes a shovel and smelts beach sand into glass, hunts slime, crafts a lamp, places and recovers it; both profiles with cold restarts.
- `tests/lantern_studio.py SIM`: focused raw-material fixtures for all three tiers; compare visible light on both displays, then save/reopen, place and recover.
- `tests/nearby_studio.py SIM --players 4 --lamp`: four Studio processes, contested pickup, shared light and independent backpacks. Not physical wireless or live service.
- `tests/wasm_session.py STUDIO_DIR server.wasm --lamp`: 1,059 authoritative intents from an empty world; the whole simulation state matches the native route, and replay cannot duplicate a lamp.
- `tests/lantern_pairs.py` (invoked by the parity runner) checks upstream furniture/player radii and the actual Level light predicate on supplied candidates. Desktop's mixed-unit rectangle broad phase is not copied: Arclet looks up installed lamps by tile and floor.

### Acorns and tree saplings

A harvested acorn plants only on grass. The sprout is walkable. Like the pinned
`SaplingTile.tick`, the first 110 applications just age it; further applications
wait while a live player, creature or boss occupies the square. Stepping off
allows the next update to grow the ordinary, solid tree. Hitting a sprout instead
returns grass, with no adult wood, acorn or apple. The full-grown tree uses the
existing multi-hit harvest and ordinary loot rolls.

The room/command/page protocol is **26**, independently of the save body. With
a growing sapling all three generators write body **26**. Without one,
classic and seeded worlds retain canonical body **24**, village worlds body
**25** (including their finite loot ledger). Once the last sapling matures
or is uprooted the world returns to its prior canonical body. World/generator
identity, placed/carried lights, independent inventories and village receipts
are unchanged. Old formats reject a forged tag for a new tile.

Saplings share the eight saved field plots with crops. A full plot or edit table
refuses the planting without taking the acorn. The handheld scheduler visits
one saved plot per world action (round-robin); 110 here counts visits, not seconds
or Java wall-clock frames. Existing instant-grown trees load unchanged. The
upstream cactus item/planting on sand is **not ported**. HUD/audio and the Java
floor-entity system are not represented by the two sapling decision pairs.

* `python arclet/tests/native_build.py sapling_test` tests refused planting,
  uprooting, blocked growth, capacity and duplicate requests.
* `python arclet/tests/parity.py` compares the actual Java `tick` and `hurt`
  with the native return and tile/age mutations for every valid age.
* `python arclet/tests/sapling_studio.py SIM` earns and plants the first acorn
  on Mono and Color, compares the visible grass and sprout tile in captured
  frames, and cold-opens a genuine older save produced by
  `sapling_legacy_fixture.cpp` built against `5d2a3d67`.
* `python arclet/tests/sapling_nearby.py STUDIO_DIR SDK_DIR` compares two
  four-client local Studio runs, one where a guest remains on the tree, and one
  where the guest leaves. No physical radio is implied.
* `python arclet/tests/sapling_wasm.py STUDIO_DIR SERVER.wasm` replays the
  fresh-world four-player command stream in the official Studio server host
  and compares the entire authority image with native execution.
* `python arclet/tests/sapling_save_upgrade.py V24_SIM V25_SIM NEW_SIM` cold-opens genuine older saves on both profiles; the next input must match the old simulator byte-for-byte, including village loot.

### Aiming and animal movement

Move close to the target and face it. The tile interaction point is 12 world pixels forward from two pixels above the player centre. Melee uses the Java directional box out to 20 pixels. Tap A once per swing. The inventory and crafting controls are under B with the default binding. Walk through the actual dropped items after the half-second pickup delay.

Pigs, cows and sheep take pixel steps on alternate active ticks. Active positions and stride survive a save or a room update. The high bit of a passive mob clock adds two motion bytes after the slime entries. Use matching builds for multiplayer. Earlier saves without the flag load at tile centres.
