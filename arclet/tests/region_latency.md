# Finite world latency: 377505499b95ad857487f08f41f058244cbbe927 vs lazy surface relief

**Scope:** actual x86-64 Studio host frame times and offline Xtensa ELFs. No hardware FPS, free-heap estimate, package, signing or deployment. Timing uses monotonic elapsed wall time on a shared Intel Xeon Platinum 8573C; the host was noisy, especially in the tails. Do not extrapolate it to ESP32.

**Change:** the 3 pure 16-scale noise samples used for relief now run only for a potential mountain, or the disjoint lowland sea test on an irregular map. Sampling does not advance the decoration RNG. No arithmetic reassociation, change to comparison thresholds, generation order, generator ID, saves, memory layout, or layer behavior.

## The frame experienced by the player

31 matched new seeds per display/build, alternating baseline and candidate process order, one CPU affinity. A fresh standalone Studio process/empty save for each run. The real controller entered the full seed in the stock editor and pressed A. Time below is present-to-present around that input: actual generation **plus creating/saving the slot, drawing and presenting the first world frame**. Headless virtual pacing; no realtime sleep, board, PNG encoding, or debug printing in a measured frame. The test records the normal Studio watchdog's existing monotonic timestamp; Studio's local profiler distribution routine computes percentiles. This is not a server/RPC profiler measurement.

| Elapsed | Original p50 / p95 | Optimized p50 / p95 |
| --- | ---: | ---: |
| Mono, confirm seed → first world frame | 14.83 / 42.48 ms | 9.66 / 25.52 ms |
| Color, same | 16.14 / 38.14 ms | 11.99 / 25.14 ms |
| Warm idle Mono frame | 0.098 / 0.235 ms | 0.097 / 0.231 ms |
| Warm idle Color frame | 0.242 / 2.158 ms | 0.238 / 0.695 ms |

The median cold transition fell by 35% on Mono and 26% on Color. No steady-state speedup is claimed. Reproduce with `python arclet/tests/region_latency_studio.py --studio STUDIO_DIR --sdk SDK_DIR --baseline ORIGINAL_ARCLET_GAME_DIR --candidate CURRENT_ARCLET_GAME_DIR`. The time probe lives only in a temporary Studio copy.

## Domain cost and repeatability

`c++ -std=c++17 -O1 -g -ffp-contract=off -Iarclet/src arclet/src/domain_*.cpp arclet/tests/region_latency.cpp -o /tmp/region_latency && /tmp/region_latency`. Run the same driver against the baseline. The cold query reads (8,8), outside the authored starter and in the last finite chunk (Java 72,72), so all four chunks must be generated. 45 distinct full-width seeds and 3 warm-ups per executable. In two baseline and two candidate runs on one CPU, order A/B/B/A:

| Cold first query | Baseline p50 range, ms | Candidate p50 range, ms |
| --- | ---: | ---: |
| Surface | 6.60–7.25 | 5.03–5.12 |
| Iron | 7.61–7.76 | 7.68–8.17 |
| Gold | 6.95–7.12 | 6.87–6.98 |
| Gem | 6.96–7.19 | 7.12–7.17 |
| Sky | 2.02–2.11 | 2.03–2.15 |
| Dungeon | 2.54–2.58 | 2.45–2.72 |

Initializing an already constructed Game via startSeeded alone took 0.83–1.38 **microseconds** p50: it does not generate terrain. Cached queries on the same cell were 16–20 ns p50; forcing front-cache collisions but keeping the active generated region gave 40–46 ns p50 (50k reads per seed). All four corpus checksums matched. The remaining cave latency is real; no change was made to cave/sky/dungeon. Unlike Surface, cave/deep layers must account for writes from later chunks before exposing earlier cells. Don't fix a pause by returning unfinished terrain. A future progressive preparation step would need a separate readiness check at world entry/depth transitions and equivalent authoritative behavior.

## Offline target memory

Both actual ESP32 and ESP32-S3 ELF links used the pinned SDK compiler/link flags (-Os), stopping before packaging or signing. Neither the file's total size nor all of its ELF data segment is the game's live heap.

| Bytes | Original ESP32 / S3 | Optimized ESP32 / S3 |
| --- | ---: | ---: |
| .text | 71,260 / 71,460 | 71,244 / 71,444 |
| .data (includes read-only material) | 101,488 / 101,488 | unchanged |
| .bss | 76 / 76 | unchanged |
| Static writable data + BSS (linker writable offset 47,136) | 54,428 / 54,428 | unchanged |
| Of that, finite terrain bank (one union, not one copy per player/layer) | 10,280 / 10,280 | unchanged |

ESP32 GCC `-fstack-usage` for the optimized source: 656 bytes for the surface chunk function's own frame (includes 512 bytes of candidate-rock bits), 112 each for CaveRegion::generateChunk and skyChunk, 96 for dungeonChunk. These are individual static stack frames, not a peak stack or whole-device RAM reading. The 10,280-byte persistent bank does not include game/session/saves, framebuffers or stack.

`initial_surface_pairs.py` compared 425,984 actual Java surface cells across all 20 settings and also 573,440 cave/sky/dungeon cells. All 999,424 tile/data pairs matched, as did layer seeds. `seeded_world_studio.py` also passed the full 292-turn Mono and Color controller route and cold reopens with matching saves.
