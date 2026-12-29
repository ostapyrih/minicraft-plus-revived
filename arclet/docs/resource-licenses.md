# Resource provenance for the Arclet port

The supplied minicraft-plus-revived-main.zip and this checkout have byte-identical src trees and matching [GNU GPL version 3](../../LICENSE) files. The Java baseline is 65420db4. Keep [Credits.md](../../Credits.md) and [the in-game credits](../../src/client/resources/assets/books/credits.txt) with the source.

| Material | Evidence and handling |
| --- | --- |
| Game code and original assets | The project distributes these together under the root GPLv3. No separate grant or exception was found in the assets directories. This is a repository-level conclusion, not an independent rights history for each contributor. |
| 464 PNG files under src/client/resources | The project credits TheBigEye, JamesTDG and Geek_Joystick for art. No separate author or copyright notice was found in the inspected PNG metadata. The title and default skin sheet feed tools/menu_assets.py. Color uses RGB565. Mono uses the bright title layer and separate 8-pixel silhouettes. |
| 10 WAV files | The supplied effects have no separate license file or embedded IART, ICOP or ILIC tags found in this review. The menu pack contains no audio. |
| 35 JSON files, 13 text files and one properties file | This includes translations, books and controller mappings. The four Help books are reflowed from assets/books. The original controller instructions describe desktop controls. |
| gamecontrollerdb.txt | Its header identifies [SDL_GameControllerDB](https://github.com/gabomdq/SDL_GameControllerDB). The [upstream license](https://github.com/gabomdq/SDL_GameControllerDB/blob/master/LICENSE) is zlib. Preserve its notice and mark alterations if redistributing the database. The archive does not identify a specific database revision. Arclet uses SDK input and excludes this file from menu.bin. |

For a public binary release, supply the matching complete corresponding source, changes and build scripts under GPLv3, retain applicable notices and provide the license. Check separate dependency terms when shipping additional software. The default pack does not include user-installed skins or external resource packs.
