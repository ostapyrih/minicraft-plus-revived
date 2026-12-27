# Arclet menu comparison

The pinned Java screens and the Arclet interface differ. This is a source inventory and a controller review, not pixel parity. The Java baseline is 65420db4. Arclet routes are defined in src/native_navigation.cpp, src/native_input.cpp and src/native_render.cpp.

| Java classes | Current Arclet behavior | Remaining differences |
| --- | --- | --- |
| TitleDisplay, PlayDisplay | Singleplayer, Multiplayer, Settings, Achievements, Help and Quit. Quit asks for confirmation. | Singleplayer combines creation and loading in one slot list. Skin selection is missing. |
| WorldSelectDisplay, WorldGenDisplay | Three slots, create or continue, seed editor, two seeded generators, death rule and local checkpoints. | No equivalent world browser, world naming or full generation settings. |
| MultiplayerDisplay | Nearby, hosted world, invitation code, temporary practice and resume. | Arclet-specific transport and room flows. Persistent online catalog remains unavailable. |
| PauseDisplay | B then Left opens Resume, Save and leave, Save world, Settings and Achievements. Leaving requires confirmation. | Saving in place applies to persistent solo worlds. World options and conditional quests are missing. |
| CraftingDisplay, RecipeMenu | B opens a recipe list. | Availability, navigation and station handling differ. |
| PlayerInvDisplay, InventoryMenu, ItemListMenu | B then Right opens the bag. | Item counts and action selection replace the desktop list controls. |
| ContainerDisplay | Chest deposit and withdrawal. | Native item selection replaces desktop transfer navigation. |
| AchievementsDisplay | Browse 14 SDK declarations with Up and Down. The profile stores a local history of accepted unlocks. | No readback of earlier platform unlocks or other devices. The Java achievement catalog is incomplete. |
| OptionsMainMenuDisplay, OptionsWorldDisplay, ControlsDisplay, LanguageSettingsDisplay, KeyInputDisplay | Settings persists coordinates and solo autosave interval. Help shows controls. | Fixed bindings and English text. World, input, language and other desktop options remain incomplete. |
| SkinDisplay, ResourcePackDisplay | Built-in assets on both panels. | No matching customization screens. |
| QuestsDisplay, TutorialDisplayHandler, BookDisplay, InfoDisplay | Help includes First steps and Controls. | No equivalent journal, guided tutorial, book reader or full Java help flow. |
| SignDisplay, SignDisplayMenu, OnScreenKeyboardMenu | D-pad editing for codes and seeds. | No sign editor or general text keyboard. |
| LoadingDisplay, LevelTransitionDisplay, PlayerDeathDisplay, EndGameDisplay | Changes occur in the play view with native feedback. | No matching transition, death and score flows. |
| PopupDisplay, TempDisplay | Native information, confirmation and backup prompts. | Different lifecycle and dismiss controls. |
| Display, Menu, RelPos | SDK drawing, native navigation state. | Framework helpers rather than separate destinations. |

Run `python tests/menu_audit.py SIMULATOR EMPTY_OUTPUT_DIRECTORY` to enumerate the Java screens and capture both display profiles. The script checks resolution, panel color counts and distinct frames. It does not infer a match from a screenshot or a matching class name.

## Verification record

The Studio controller pass covers 23 states per display. These include the world and network routes, settings, coordinate HUD, achievements, both help pages, manual save feedback and both exit confirmations. Tests compare frames on returning to the selected row, wrapping the achievement list and reopening saved settings. Mono uses 128 by 64 pixels with two colors and Color uses 320 by 240. The inventory includes helper classes among 36 Java classes.

The separate Mono ESP32-S3 QEMU check covered installed solo play, HOME and reopening the slot. Both launches exited cleanly. The game task had 2,820 bytes minimum stack headroom. It did not test a physical panel or the radio. Studio loopback, WASM and local SDK award delivery are separate checks.
