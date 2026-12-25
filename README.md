**English** · [简体中文](README.zh_CN.md)

# Star Coil

A three-button snake game for FoloToy AI Passport. Collect ten stars to win. Grab a star directly in Relax or close a loop around several for a bigger score. Play offline.

| Menu | Opening | First loop | Pause |
| --- | --- | --- | --- |
| ![Menu](assets/screens/en0.png) | ![Opening](assets/screens/en1.png) | ![Loop](assets/screens/en2.png) | ![Pause](assets/screens/en3.png) |

The screenshots use the game's LVGL renderer on a desktop. The [illustrated cover](assets/cover.png) is AI-generated.

## Play

- Press OK to start in Relax, or use Up and Down to select a challenge. Hold OK on the menu to change language.
- Up turns left and Down turns right relative to the snake's head. Eat apples to grow. One star in a loop earns 100 points, two earn 400. Each mode saves its own best score.
- **Relax** moves slowly. Cross an edge to reappear on the opposite side. Touch a star for 30 points. Empty loops shorten the snake. Only red X marks cost a life. You start with three lives. After a hit, press OK to continue if you have lives left.
- **Step** and **Arcade** require loops. Hitting a wall, touching a star or closing an empty loop ends the run. Step advances one tile per tap. Turn with Up or Down or go straight with OK. Try Down once and OK four times for the first loop.
- In Relax or Arcade, press OK to pause or resume. Hold OK to return to the menu. Press OK after a round to retry.

## Build

Start with [ESP-IDF 5.5.3](docs/development/engineering/environment-setup.md) for ESP32-C3 and activate the environment. Run either command from the repository root. Copy the merged file before building another variant.

```sh
./tools/validate.sh
STAR_COIL_LANGUAGE=en ./tools/validate.sh
```

The default menu is Chinese. The second command starts in English. Both produce `build/FoloToy-AI-Passport-full.bin`. Read the [flash layout and storage notes](docs/development/engineering/firmware-layout.md) before installing.

The portable [game engine](main/coil.c) is tested by [test_coil.c](tests/test_coil.c). The firmware builds the game and the board drivers only. The original platform examples remain as test fixtures. The hardware baseline comes from [FoloToy AI Passport](https://github.com/FoloToy/ai-passport) under the [MIT license](LICENSE). The 16 px font is a subset of Noto Sans CJK SC Regular, generated with lv_font_conv 1.5.3 from printable ASCII and [these symbols](assets/symbols.txt) under the [SIL Open Font License](assets/OFL.txt).
