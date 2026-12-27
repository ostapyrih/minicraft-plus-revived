# Arclet menu comparison

The pinned Java screens and the Arclet interface differ. This is a source inventory and a controller review, not pixel parity. The Java baseline is 65420db4. Arclet routes are defined in src/native_navigation.cpp, src/native_input.cpp and src/native_render.cpp.

| Java classes | Current Arclet behavior | Remaining differences |
| --- | --- | --- |
| TitleDisplay, PlayDisplay | The first screen lists Singleplayer and Multiplayer. | Java Title opens Play with load and create choices. Settings, skins, achievements, help and quit are absent from the Arclet root. PlayDisplay also exists in Java, separately from the active title route. |
| WorldSelectDisplay, WorldGenDisplay | Three slots, create or continue, seed editor, two seeded generators, death rule and local checkpoints. | No equivalent world browser, world naming or full generation settings. |
| MultiplayerDisplay | Nearby, hosted world, invitation code, temporary practice and resume. | Arclet-specific transport and room flows. Persistent online catalog remains unavailable. |
| PauseDisplay | B then Left opens Return to game and Save and leave. | No standalone save command, world settings, achievement list, conditional quests or Java exit confirmation. |
| CraftingDisplay, RecipeMenu | B opens a recipe list. | Availability, navigation and station handling differ. |
| PlayerInvDisplay, InventoryMenu, ItemListMenu | B then Right opens the bag. | Item counts and action selection replace the desktop list controls. |
| ContainerDisplay | Chest deposit and withdrawal. | Native item selection replaces desktop transfer navigation. |
| AchievementsDisplay | Events are delivered to Arclet profile achievements. | No in-game Java achievement browser. |
| OptionsMainMenuDisplay, OptionsWorldDisplay, ControlsDisplay, LanguageSettingsDisplay, KeyInputDisplay | Fixed gamepad bindings and English game menus. | No matching settings screens. |
| SkinDisplay, ResourcePackDisplay | Built-in assets on both panels. | No matching customization screens. |
| QuestsDisplay, TutorialDisplayHandler, BookDisplay, InfoDisplay | Brief status messages. | No equivalent journal, guided tutorial, book reader or full Java help flow. |
| SignDisplay, SignDisplayMenu, OnScreenKeyboardMenu | D-pad editing for codes and seeds. | No sign editor or general text keyboard. |
| LoadingDisplay, LevelTransitionDisplay, PlayerDeathDisplay, EndGameDisplay | Changes occur in the play view with native feedback. | No matching transition, death and score flows. |
| PopupDisplay, TempDisplay | Native information, confirmation and backup prompts. | Different lifecycle and dismiss controls. |
| Display, Menu, RelPos | SDK drawing, native navigation state. | Framework helpers rather than separate destinations. |

Run `python tests/menu_audit.py SIMULATOR EMPTY_OUTPUT_DIRECTORY` to enumerate the Java screens and capture both display profiles. The script checks resolution, panel color counts and distinct frames. It does not infer a match from a screenshot or a matching class name.
