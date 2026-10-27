The classic tile-matching puzzle for the Flipper Zero, on its 128x64 one-bit
screen. A field of 20 columns by 10 rows of blocks in five patterns: pick a
group of touching blocks of the same pattern to clear it, let the rest fall and
close up, and keep going until no two matching blocks touch any more. Clear the
whole field and the game pays a perfect bonus.

This is a port, not an original game. **SameGame** was written by **OBONO** for
the [Arduboy](https://www.arduboy.com) and released in December 2019 under the
MIT license. This repository carries it over to the Flipper Zero: the Arduboy
library is gone, and the game code now runs on a Flipper platform layer,
drawing into its own framebuffer that is copied onto the firmware's canvas,
playing its tunes on the speaker and keeping its records on the SD card.

## The field

The blocks are 5x5 pixels on a 6 pixel grid, dealt at random. Moving the cursor
over a block highlights its whole group: every block of the same pattern joined
to it up, down, left or right, blinking in place. **OK** removes a group of two
or more. The blocks above drop into the holes, a column that empties
disappears, and the field closes up and re-centres on the screen. The game is
over when no two blocks of the same pattern touch.

| Group | Points |
|---|---|
| 2 blocks | 0 |
| 3 blocks | 1 |
| 5 blocks | 9 |
| 10 blocks | 64 |
| 20 blocks | 324 |
| Whole field cleared | +1000 |

A group of n blocks is worth (n - 2) squared, so one big group pays far more
than the same blocks taken a few at a time. The last move can be undone from
the pause menu.

## Menus and records

The title menu offers **Game Start**, **Record** and **Credit**. Record shows the
ten best scores, the number of games played and the total time played; a game
counts as played from its first move. The result screen announces a new record
when you beat the top score.

The pause menu offers **Continue**, **Undo Last Move** when there is a move to
undo, **Restart Game** and **Back To Title**. Restarting or leaving a game after
the first move asks first.

## Pattern editor

Once your best score reaches 1000, or you have played for a total of one hour,
the title menu gains **Design Pattern**: an editor for the 5x5 pixel pattern of
each of the five block types. The designs are saved with the records. Its menu
can discard the changes made since the editor was opened, or restore the
default set.

## Controls

On the field:

| Key | Action |
|---|---|
| Arrows | move the cursor; it wraps around the edges and repeats when held |
| OK | remove the highlighted group |
| Back | open the pause menu |
| Back long | exit the app |

On the result screen, hold **OK** to look at the final field and press **Back**
to choose between retrying and returning to the title. A perfect clear opens
that choice on its own.

In the menus, **Up** and **Down** move, **OK** confirms, and **Back** switches
the sound on or off, shown by the speaker icon in the corner. On the Record and
Credit screens, **OK** or **Back** returns to the title.

In the pattern editor:

| Key | Action |
|---|---|
| Up / Down | choose a block type |
| OK | edit the chosen block |
| Arrows while editing | move over the dots |
| OK while editing | flip a dot; hold it and move to paint |
| Back | return to the block list, or from there open the editor menu |

Sound starts off when the Flipper is in stealth mode.

## How it works

The game logic is OBONO's original, kept close to the Arduboy code. The field
is one 32-bit word per column with three bits per block, and the group under the
cursor is found by a flood fill that walks runs of blocks column by column and
marks them in a 16-bit mask per column. The whole record, ten scores, the play
counter, the play time and the five block patterns, packs into 42 bytes.

The port replaces everything under that logic. The game still calls the
`MyArduboy` class it was written against, but behind it is now a Flipper
platform layer: a 1 KB framebuffer with its own drawing primitives and the
original's small font, which the draw callback copies, inverted, into the
firmware's canvas buffer. Input arrives as Flipper key events through a message
queue and is folded into the button bitmask the game expects, with OK as the
Arduboy's B button and Back as its A button. Back pressed together with another
key acts at once; alone it acts on release, and held for 800 ms it closes the
app. The frame loop runs at 60 frames per second, the original note streams are
played on the speaker between frames, and the Arduboy's RGB LED is not used.
The records live in a 64-byte file at `/ext/apps_data/samegame/samegame.save`,
in place of the Arduboy's EEPROM.

## Building

The easiest way is [qUnleashed Desktop](https://github.com/DarkFlippers/qUnleashed)
and its Flibler tool (Tools > Flibler): point it at this repository, either the
Git URL or a local folder, pick the firmware channel, and it builds the `.fap`
on your computer when the SDK and toolchain are ready, or on the build server
otherwise, and can install it straight onto the connected Flipper.

The manual way is the firmware's build tool. Put the repository in
`applications_user/` of an Unleashed (or compatible) firmware tree and run:

```
./fbt fap_samegame
```

## License

SameGame and this port are released under the [MIT License](LICENSE). The
in-game credits carry the original notice: programmed by OBONO and released
under the MIT license.

## Credits

**SameGame** is the work of **OBONO** (December 2019), written for the Arduboy
against Arduboy Library 1.1.1 -
[community.arduboy.com/t/samegame-a-famous-tile-matching-puzzle/8407](https://community.arduboy.com/t/samegame-a-famous-tile-matching-puzzle/8407).

The Flipper Zero port is by ApertureFox Technology.

## Donation

| Service | Remark | QR Code | Link |
|---|---|---|---|
| <img src="https://cdn.simpleicons.org/boosty" alt="Boosty" width="14"/> **Boosty** | Support the project | <div align="center"><a href="https://boosty.to/apfxtech/donate"><img src="https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https%3A%2F%2Fboosty.to%2Fapfxtech%2Fdonate" alt="Boosty donation QR code" width="140"/></a></div> | [boosty.to/apfxtech/donate](https://boosty.to/apfxtech/donate) |
| <img src="https://raw.githubusercontent.com/gist/PonomareVlad/55c8708f11702b4df629ae61129a9895/raw/1657350724dab66f2ad68ea034c480a2df2a1dfd/YooMoney.svg" alt="YooMoney" width="14"/> **YooMoney** | RU payments only | <div align="center"><a href="https://yoomoney.ru/fundraise/1IV33POM6H4.260711"><img src="https://api.qrserver.com/v1/create-qr-code/?size=180x180&data=https%3A%2F%2Fyoomoney.ru%2Ffundraise%2F1IV33POM6H4.260711" alt="YooMoney donation QR code" width="140"/></a></div> | [yoomoney.ru/fundraise/1IV33POM6H4.260711](https://yoomoney.ru/fundraise/1IV33POM6H4.260711) |
