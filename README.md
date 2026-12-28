# Choplifter for CHGame

Sixty-four hostages, three helicopters. Break open the barracks, land among the crowd and fly them home, sixteen at a time, past tanks and jets.

This is Press Play On Tape's Arduboy game, by Filmote and tested by Keyboard Camper, ported to CHGame. The Arduboy project is kept unchanged in [Choplifter/](Choplifter/).

## Controls

| Button | Title | Playing |
|---|---|---|
| UP | Move up the menu | Climb. Let go to sink and land |
| DOWN | Move down the menu | |
| LEFT / RIGHT | On SOUND: on or off | Lean, and so fly, that way |
| A | Choose | Fire ahead. Facing front, or with the nose well down, drop a bomb |
| B | Choose | Turn round: side, front, other side |
| START or SELECT | Choose | Pause, to continue or quit. Hold START for 3 s to go back to the CHGame menu |

- **Barracks** open after five hits. The first is open already.
- **Tanks** take four hits on EASY and six on HARD, fired or dropped from low down.
- **Your helicopter** takes three hits. It smokes as it is damaged.
- **At home**, land on the pad and wait while they get out.
- **HARD:** you fall faster, a steep fast landing is a crash, landing on hostages kills them, and the tanks fire more often.
- **Jets** come on the third sortie on EASY, and from the second on HARD. A warning flashes at the edge they are coming from, at their height: climb, dive, or shoot first. They can't hit you on the ground.

Along the top: the dead, those aboard, those safe, your armour over the helicopters you have left, and a radar with the base on the right.

## Art

Every image is a PNG in [art/](art/), at the size it is drawn. Edit them with any paint program, then rebuild the image data and the game:

```
python3 scripts/make_art.py
```

This writes [src/images/Sprites.h](src/images/Sprites.h) and [Sprites.cpp](src/images/Sprites.cpp), plus `art/sheet.png` (every sprite, 4×) so you can check the result. Python needs Pillow.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the PNGs are indexed in the game's 15 colours. Any other colour becomes the nearest of those. To pick them in an editor, use `art/palette/Choplifter.clr` (the Mac colour picker) or `Choplifter.ase` (Photoshop, Aseprite, Affinity, Pixelmator).
- **Time of day:** colours 2 to 7 (the sky, sand and its shade) change from sortie to sortie: `Day`, `Dusk` and `Night` in [src/utils/Palettes.h](src/utils/Palettes.h). The PNGs show Dusk. If you change `Dusk`, change `PAL` in `scripts/make_art.py` to match, then run `python3 scripts/make_swatches.py`.
- **Helicopter:** `Heli_*` are the bodies, 38 × 24 and facing left. The game turns them round. `Side_1` to `6` go from level to nose down, `Back_1` to `5` lean backwards, `Turn_*` and `Front*` are the turn on the spot, and `Swing_*` the turn at speed. Each has its rotor in `Rotor_*_1` to `4`, drawn over it.
- **Tank:** `Tank_1` and `2` are the tracks, and `Tank_Turret_1` to `3` go over them, pointing right to upright. A turret stands on the hull by its bottom row, so its picture can be made taller for a longer gun.
- **Hostages:** silver is the shirt, which the game draws in four colours. `Hostage_*` face left.
- **Hills:** `Hills_Far` and `Hills_Near` repeat, so their left and right ends should meet.
- **Fence:** `Fence_1` to `5` are its posts, from the furthest to the nearest.
- **Sets:** the images the game picks by number are listed in [src/images/Images.cpp](src/images/Images.cpp).
- **Splash screen:** the `Splash_*` images are Regicide's, with their own palette, `SPLASH_PAL`.

Keep the helicopter, tank and barracks at their sizes: hits are worked out from their places.

`scripts/draw_art.py` drew the first version of the PNGs, colouring the Arduboy's own pictures. It never overwrites one that exists unless you name it (`python3 scripts/draw_art.py Tank_1`) or pass `--force`, so your edits are safe.

## Changes from the Arduboy version

- **Screen:** the whole 128 × 128, in colour. The sky is about twice as high, with hills, clouds, stars and a moon behind, and its colours dithered into each other.
- **Movement:** the game still thinks 25 times a second, but draws 50, so flying is smoother at the same speed.
- **New:** jets, the radar, smoke, sparks and screen shake, pause, a title menu, and the most hostages saved kept for EASY and HARD.
- **Edges:** the world ends just past the base and beyond the far fence. The original flew on for ever.
- **Fixes:**
  - Pressing B with LEFT or RIGHT could overfill the list of moves to come and leave the helicopter in the wrong attitude.
  - Landing on a hostage when facing front marked the wrong one.
  - Landing on hostages was tested in a way that almost never came true. It now works on HARD, and is harmless on EASY, as it was in practice.
  - Bullets hit hostages from one side only.
  - Bullets still hit destroyed tanks.
  - A fast landing could leave the helicopter a few pixels into the ground.
  - Changing direction while facing front pushed the wrong way for a moment.
  - Hostages came out of a barracks all in one spot. They now come out one after another.

## Building

Open `Choplifter_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This writes `build/rev0/Choplifter_CH.bin` and `build/rev1/Choplifter_CH.bin`. A build uses about 38 KB of the 50.9 KB of flash and 13.3 KB of the 18.4 KB of RAM.

To pack both into `build/Choplifter_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu picture is [docs/cart.png](docs/cart.png), which `python3 scripts/make_cart.py` remakes from the host test's title screen.

## Testing on a computer

```
sh scripts/host_test/run.sh
```

An autopilot plays the game on a Mac with stand-ins for the CHGame library: a rescue from take-off to unloading, barracks, tanks, jets, crashes, all three sorties and the end. Beside it, 100 games of random buttons run with the counts checked every frame. It saves a frame of each step to `scripts/host_test/shots/`, and stops on undefined behaviour or anything that doesn't go as it should.
