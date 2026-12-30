# Native Mods Bridge

Makes mods built for VODKA and classic Tequila load on **Tequila's native PC version**.

If you moved from VODKA to Tequila, turned on "Experimental: Native PC renderer", and your mods stopped loading (or the game fell back to classic), this is for you.

## What you need

- Tequila 0.7.1 with the native version turned on (game build 1.0.2.1)
- For VISE mods: VISE 1.0.1 or newer, installed beside `tequila.exe`

## Install

1. Close the game.
2. Download `00-native-mods-bridge.dll` from this page.
3. Put it in the `mods` folder beside `tequila.exe`. Keep the `00` at the front of the name, because it has to load first.
4. Start the game.

To remove it, delete that one file. It does not change your game, saves or other mods.

## What it does

- Starts VISE. The native version does not load it by itself.
- Shows mods the game's original size. The native game is 24 KB bigger, and many mods refuse to run when the size is different.
- Stops the Achievements mod (3.2.1 by SumoNoir) from crashing the native version, and passes it the progress Tequila records.
- With VISE 1.0.1, stops it from storing mod data in the story save, because on native that data never reaches the save ([VISE issue 508](https://github.com/letilav0/VISE/issues/508)). Mods with their own backup file use that instead. VISE 1.2.0 and newer have their own fix for this and store it in the story save again, also with the bridge installed.

In classic mode it does nothing.

## Tested

One PC so far: RTX 5070, Windows, Tequila 0.7.1, in story mode.

| Mod | Version |
| --- | --- |
| VISE | 1.0.1 |
| Rent Mod | 1.0 |
| More Saved Outfits and Rename | 1.0.1 |
| Extended Trunk Outfits | 1.0.0 |
| Achievements | 3.2.1 |
| Homestead | 0.5.1 |
| Motels | 0.7.3 |

"Tested" means each mod attached to the game and its own log showed no failure. Not every feature of every mod was tried. Reports for other mods and PCs are welcome in Issues.

## Known limits

- Made for Tequila 0.7.1 only. An update can break it or make it unneeded. Remove it if Tequila adds this itself.
- VISE takes about 20 seconds to start. Mods attach after that.
- On native with VISE 1.0.1, what you own in Rent Mod is kept in one file for all saves, not inside each save.
- Homestead 0.3.0: its phone app closes again right after you open it on native. Update to 0.5.1, which has no phone app and opens with the H key instead. Its menu was opened and works.
- If you install the Achievements mod, Tequila's own achievement pop-ups and extra pause menu entries are turned off so you don't see things twice.

## Something wrong?

Look at `logs\native-mods-bridge.log` beside `tequila.exe`, and include it if you open an issue. If the game will not start, delete the bridge and try again.

## Build it yourself

```
zig cc -target x86_64-windows-gnu -shared -Os -s -o 00-native-mods-bridge.dll native-mods-bridge.c
```

## Credits

Written with Claude. Thanks to the people behind Tequila, VISE and the mods above.

This repo has no game code or files, and none of the mods. Get those from their authors. It is not made by or connected to Rockstar Games, Take-Two, Tequila, VODKA, VISE or any mod author.
