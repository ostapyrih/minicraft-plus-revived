# Working on the Minicraft+ Arclet port

These rules apply to `arclet/`. Keep the upstream Java project, assets, GPL notices, and pinned upstream commit intact. The game must work on both Arclet Mono and Color. Do not publish firmware, Store builds or production services from this fork.

## Structure
- Put gameplay state and mechanics in platform-independent modules: player/actions, inventory/crafting, combat/mobs, terrain/generation. The domain must not know about Arclet SDK, screens, controller buttons, sockets, cloud credentials, or WASM exports.
- Use small, readable C++ interfaces and real separately compiled `.cpp` implementations. Headers are for contracts, value types, constants, templates and generated data, not a way to stuff the entire game into one translation unit.
- Keep the native entry point thin. Screens can draw and translate input into domain commands; no duplicate game rules in a screen, client, or server. Use Arclet 2D and game_ui rather than porting the Java renderer. Convert original art deterministically at build time; do not overwrite originals.
- Isolate codecs and storage from rules; isolate nearby/online transports from authoritative simulation. Singleplayer, nearby host, and server WASM must execute the same rules. Clients send intent, not authoritative inventory/loot mutations.
- The pinned SDK compiles native project `*.cpp` files separately, but its WASM builder accepts one server source only. If needed, generate a small WASM-only bridge referencing canonical translation units, with a stale-check test. Never manually maintain a second copy of gameplay. Do not include implementation files from other implementations as an ordinary native build technique.

## Contracts and verification
- Preserve the meaning of existing local saves and wire versions. Version intentional changes; migrate old saves or explicitly reject an unknown/corrupt format without overwriting it. Test duplicates, late packets, reconnect, conflicting revisions and failed commits. Do not automatically merge local and online worlds or reassign a departed guest's inventory.
- Persistent online worlds belong to their authenticated owner. The server alone publishes immutable Storage data and conditionally updates the corresponding Database pointer after the blob succeeds. Keep the actual game-side integration explicitly unavailable until both trusted platform capabilities exist. A test fake is never live storage.
- Pair ported gameplay functions with the actual pinned upstream Java, same inputs, controlled time/RNG, and compare the return **and mutations**. Maintain the complete auditable gameplay inventory and SDK-exclusion list. Do not count lines, screenshots, mock-only checks, or an entire feature as a passing function pair.
- Run the controller path and save/reopen on Mono and Color; run four nearby Studio clients and the real game WASM in the Studio host when changes affect shared behavior. Distinguish Studio loopback, simulated fixtures, a Development server and physical ESP-NOW. Never report a live or hardware check unless it actually ran.
- Commit coherent working increments; no giant unreviewable rewrites, speculative abstractions, unrelated cosmetics, or false claims of full source-game parity.


## Gameplay acceptance (required)
- Follow [ACCEPTANCE.md](ACCEPTANCE.md) for every gameplay change. Start with a failing differential test against the pinned Java implementation. Record the first divergent input and state. A feature stays unverified until the same test and its integration checks pass.
- The owner must explicitly approve each simplification **before implementation**. Record the scope and approval reference in the review. Silence, device limits, existing deviations and previous test results grant no permission. Approved deviations still count as deviations.
- Run `python arclet/tests/parity.py` from the repository root. Missing evidence, partial coverage, differences, skipped cases and changed inventories block acceptance. Do not remove a test, narrow the input set, change the Java baseline, weaken a comparison or reclassify gameplay as SDK code to make a run green.
- Report actual comparisons, untested paths and release status separately. A passing build, native replay, Java fixture subset, simulator or multiplayer test cannot establish full gameplay parity.

## Mono and Color must ship together
- In the same change as any new or changed visible asset, animation, HUD, menu or effect, design and verify its Mono and Color presentations. Never defer the Mono pass. Keep gameplay, timing, facing and interaction cues consistent on both profiles.
- Author readable 8×8 masks in `tools/mono_art.py` for the native 128×64 display. Use shape, negative space and contrast for cues conveyed by color. Preserve original source files and generate headers through the asset tools. A missing Mono design blocks the change.
- Follow the dual-display checks in [ACCEPTANCE.md](ACCEPTANCE.md). Record the screens and states inspected on both profiles, plus memory or frame-time costs for renderer changes.
