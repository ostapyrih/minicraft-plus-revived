# Arclet menu comparison

The pinned Java screens and the Arclet interface differ. This is a source inventory and a controller review, not pixel parity. The Java baseline is 65420db4. Arclet routes are defined in src/native_navigation.cpp, src/native_input.cpp and src/native_render.cpp.

| Java classes | Current Arclet behavior | Remaining differences |
| --- | --- | --- |
| TitleDisplay, PlayDisplay | Original title with Play, Options, Skins, Achievements, Help and Quit in Java order. Right opens Arclet multiplayer. | Play still combines creation and loading in one slot list. No desktop update link. |
| WorldSelectDisplay, WorldGenDisplay | Three slots, create or continue, seed editor, two seeded generators, death rule and local checkpoints. | No equivalent world browser, world naming or full generation settings. |
| MultiplayerDisplay | Nearby, hosted world, invitation code, temporary practice and resume. | Arclet-specific transport and room flows. Persistent online catalog remains unavailable. |
| PauseDisplay | B then Left opens Return to Game, Options, Achievements, Save Game and Main Menu. Save resumes solo play. Main Menu defaults to Cancel. | Persistent solo saves only. World options and conditional quests are incomplete. |
| CraftingDisplay, RecipeMenu | B opens a recipe list. | Availability, navigation and station handling differ. |
| PlayerInvDisplay, InventoryMenu, ItemListMenu | B then Right opens the bag. | Item counts and action selection replace the desktop list controls. |
| ContainerDisplay | Chest deposit and withdrawal. | Native item selection replaces desktop transfer navigation. |
| AchievementsDisplay | Browse 15 SDK declarations with Up and Down. The profile stores a local history of accepted unlocks. | No readback of earlier platform unlocks or other devices. The Java achievement catalog is incomplete. |
| OptionsMainMenuDisplay, OptionsWorldDisplay, ControlsDisplay, LanguageSettingsDisplay, KeyInputDisplay | Settings persists coordinates and solo autosave interval. Help shows controls. | Fixed bindings and English text. World, input, language and other desktop options remain incomplete. |
| SkinDisplay, ResourcePackDisplay | Select and preview the four built-in skins. Confirm saves the selection and triggers Fashion Show. | No external skins, resource pack browser or remote skin replication. |
| QuestsDisplay, TutorialDisplayHandler, BookDisplay, InfoDisplay | Help includes all four original books. Left and Right turn pages. B restores focus. | No journal or guided tutorial. Text wraps to each panel. |
| SignDisplay, SignDisplayMenu, OnScreenKeyboardMenu | D-pad editing for codes and seeds. | No sign editor or general text keyboard. |
| LoadingDisplay, LevelTransitionDisplay, PlayerDeathDisplay, EndGameDisplay | Changes occur in the play view with native feedback. | No matching transition, death and score flows. |
| PopupDisplay, TempDisplay | Native information, confirmation and backup prompts. | Different lifecycle and dismiss controls. |
| Display, Menu, RelPos | SDK drawing, native navigation state. | Framework helpers rather than separate destinations. |

Run `python tests/menu_audit.py SIMULATOR EMPTY_OUTPUT_DIRECTORY` to enumerate the Java screens and capture both display profiles. The script checks resolution, panel color counts and distinct frames. It does not infer a match from a screenshot or a matching class name.

## Verification record

The Studio controller pass covers 25 states per panel. Run `python tests/menu_pairs.py SIMULATOR` with a JDK. It compares title pixels, menu order, all book words, and navigation against the Java turnPage method with rendering stubbed out. The books occupy 62 pages on Mono and 25 on Color. The Mono logo uses the light foreground only. The Color logo uses the RGB565 palette and 2x panel scaling.

The separate Mono ESP32-S3 QEMU check covered installed solo play, HOME and reopening the slot. Both launches exited cleanly. The game task had 2,788 bytes minimum stack headroom. It did not test a physical panel or the radio. Studio loopback, WASM and local SDK award delivery are separate checks.

## Device and transport checks

The updated development package is 411,112 bytes including a 21,226-byte menu resource. The preceding build was 364,316 bytes. In the two Mono ESP32-S3 QEMU launches the minimum stack headroom was 2,788 bytes, down 32 bytes. Both runs reported a 9,520-byte internal heap peak and exited with code zero. These measurements cover the title and solo play, not every book, skin, board or network state.

The stock simulator checks menu navigation, local persistence, four-player Nearby and cold rehosting. The separate seeded Nearby test captures the terrain layer in a temporary build before sprites obscure it. A cold replay checks every terrain pixel across water animation phases. Replacing the guest's seed must produce a mismatch. This layer test does not check mob or peer placement.
