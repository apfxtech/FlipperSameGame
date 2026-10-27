# SameGame

The classic tile-matching puzzle on the 128x64 one-bit screen. A field of 20 by 10 blocks in five patterns: pick a group of touching blocks of the same pattern and it vanishes, the blocks above fall into the gap and empty columns close up. The bigger the group, the more it is worth, and the game is over when no two matching blocks touch any more.

SameGame is a Flipper Zero port of the Arduboy game by OBONO, released in December 2019 under the MIT license. The port by ApertureFox Technology runs the original game code on a native Flipper platform layer: its own one-bit framebuffer copied onto the Flipper canvas at 60 frames per second, the original tunes on the speaker, and the records kept on the SD card.

## The field

Moving the cursor over a block highlights its whole group: every block of the same pattern joined to it up, down, left or right. Only a group of two or more can be removed. When it goes, the blocks above drop into the holes, a column that empties disappears, and the field closes up and re-centres on the screen.

## Scoring

- **Groups** - a group of n blocks scores (n - 2) squared: two blocks score nothing, five score 9, twelve score 100.
- **Perfect** - clear the whole field and 1000 points are added on top.
- **Undo** - the last move can be taken back from the pause menu.

The ten best scores, the number of games played and the total time played are kept on the SD card and shown on the Record screen. Beating the top score is announced as a new record on the result screen.

## Pattern editor

Once your best score reaches 1000, or you have played for a total of one hour, the title menu gains Design Pattern: an editor for the 5x5 pixel pattern of each of the five block types. Your designs are saved with the records, and the default set can be restored at any time.

## Controls

On the field:

- **Arrows** - move the cursor; it wraps around the edges and repeats when held
- **OK** - remove the highlighted group
- **Back** - open the pause menu: continue, undo the last move, restart, or back to the title
- **Back long** - exit the game

On the result screen, hold **OK** to look at the final field, and press **Back** to choose between retrying and returning to the title.

In the menus, **Up** and **Down** move, **OK** confirms, and **Back** switches the sound on or off, shown by the speaker icon in the corner. Restarting or leaving a game after the first move asks first.

In the pattern editor, **Up** and **Down** choose a block and **OK** opens it. The arrows then move over its dots, **OK** flips a dot (hold it and move to paint), and **Back** returns to the block list, where **Back** opens the editor menu.

Sound starts switched off when the Flipper is in stealth mode.

## Credits

Original Arduboy game by **OBONO**, released under the MIT license - [Arduboy community thread](https://community.arduboy.com/t/samegame-a-famous-tile-matching-puzzle/8407). Flipper Zero port by **ApertureFox Technology**.
