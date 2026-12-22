# Seeded-world controller regression

- `python arclet/tests/seeded_world_studio.py /path/to/Studio/simulator`: from empty saves, use the public 16-digit editor for seed `8000000100000100`. Execute ordinary D-pad/action inputs: cross from the initial 128×128 island to expansion; clear the tree at (64, −5); close/reopen at (64, −4); walk back to (0, 0) and reopen. No location, resources, enemies, or elapsed turns are injected. Compare both complete Mono/Color saves at both stops. The C++ route planner only chooses legal buttons, and never writes to the files these controllers play.
- `python arclet/tests/seeded_world_nearby.py /path/to/Arclet-Studio /path/to/Arclet-SDK` (Pillow needed): build in a temporary directory. The pinned Studio uses a fixed loopback multicast port for Nearby; the test substitutes just a fresh UDP port in a temporary copy of the Studio transport. Game, protocol, shared SDK and source checkouts are unchanged. Mono host and Color guest each open and render their own different locally-created seed in the same live process before joining. The guest's eight ordinary inputs clear a tree in the host's world. Check the owner save, exclusive guest loot/ack, the untouched guest save, and actual live terrain pixels from **both** cameras against companion cold solo renders. Only player cells and the HUD are masked. Re-rendering the guest camera with its old local seed must disagree. The auxiliary camera-render copies are not used to drive the live players.

## Java reference points

The native coordinates below use the centered convention; add 64 to both axes for Java coordinates. Values were recorded from the original Java at `65420db46b8a32fdc81182d1eb7468e959051671`: the `initial_surface_pairs.py` LevelGen oracle (four chunks beginning at 0,0, island/normal) and the `expansion_pairs.py` ExpansionOracle (chunk 2,0; elevation 0; deterministic per-cell feature clock). The tests check these independently known environment values in addition to the gameplay mutations.

| World seed (hex) | (3,0), (3,1) | (63,−4), (63,−5) | (64,−4), (64,−5) |
| --- | --- | --- | --- |
| 8000000100000100, solo | water, water | grass, grass | grass, tree |
| 8000000100000102, host | tree, tree | grass, grass | grass, grass |
| 8000000200000102, guest | grass, grass | grass, grass | sand, sand |

These are Studio/loopback checks, not physical hardware or a deployed service.
