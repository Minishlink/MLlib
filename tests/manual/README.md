# Manual tests

A program for what automatic tests can't tell: colored flash on exit, sound, vibration, PAL, console mode, Wiimotes that disconnect. Run it before each release.

Each page says what to do and what must happen. Answer with + (works) or - (doesn't work). After a test that ends the program, start it again: it asks whether the exit was right.

Results are added to `mllib_manual.txt` on the SD card, with the video mode. Without a card, they are lost on exit, and nothing is asked. In the menu, 1 starts a new run. For longer sounds, put your own `test.mp3` and `test.mod` on the card.

| Wiimote | GameCube | |
|---|---|---|
| Up, Down | D-pad or stick | choose |
| A | A | open, or do what the page says |
| + / - | R / L | works / doesn't work |
| 1 / 2 | X / Y | other actions of the page |
| HOME | START | back, or exit from the menu |

## On a real Wii

Open the Homebrew Channel, then `make -C tests manual WII=<ip>`. Or build with `make -C tests manual`, and copy `tests/manual/manual.dol` to the SD card as `apps/manual/boot.dol`, which is easier to start again after each exit.

* Do the video test once per mode of the settings of the Wii: 50 Hz (PAL), 60 Hz, and 480p with a component cable.
* Try the exits from the Homebrew Channel, with vibration enabled in the settings of the Wii.

## In Dolphin

By hand, open `manual.dol` in Dolphin. For an agent, `tests/manual.sh` presses buttons, takes pictures and shows what the program reports:

```
make -C tests manual
tests/manual.sh start          # PAL=1, RATIO=4:3 for another TV
tests/manual.sh press DOWN A   # open the second test
tests/manual.sh shot           # path of a picture
tests/manual.sh log            # "show <page>", "select <test>", "result PASS <test>"...
tests/manual.sh press PLUS     # it works
tests/manual.sh stop
```

* Wiimote that disconnects: `press TWO`. The log must say `buttons released: OK`, then any button connects it again.
* POWER: `stop` presses it. Then `start` to answer. RESET is only in the Emulation menu of Dolphin, so not for the script.
* Sound: in `tests/build/manual/Dump/Audio`, once stopped. The MP3 is at 440 Hz and lasts 2 seconds, the MOD at 262 Hz.
* After a return to the Wii menu, Dolphin may stay open: `stop`.
* Console mode: `shot` shows the page before it. The last picture of `tests/build/manual/Dump/Frames`, once stopped, is the right one.
* The card is the folder `tests/build/manual/Load/WiiSDSync`, up to date once stopped.

Dolphin can't show the colored flash, vibration, frames that are cut, sound that cracks, or how a TV shows PAL. Leave those to a real Wii: press HOME instead of answering.
