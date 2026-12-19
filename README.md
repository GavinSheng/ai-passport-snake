**English** · [简体中文](README.zh_CN.md)

# Star Coil

A three-button snake game for FoloToy AI Passport. Steer **around** a star, then bite your own trail to close the loop. Gather ten stars to light up the sky. Everything runs offline.

| Menu | Opening | First loop | Pause |
| --- | --- | --- | --- |
| ![Menu](assets/screens/en0.png) | ![Opening](assets/screens/en1.png) | ![Loop](assets/screens/en2.png) | ![Pause](assets/screens/en3.png) |

The screenshots use the game's LVGL renderer on a desktop. The [illustrated cover](assets/cover.png) is AI-generated.

## Play

- On the menu, hold OK to switch language. Up or Down selects Step Mode or Arcade. Press OK to start.
- Up turns left and Down turns right **relative to the head**. In Step Mode each turn also advances one tile. Tap OK to go straight. For the first star, tap Down once, then OK four times, one tap per step.
- Arcade moves automatically and speeds up with each star. Tap OK to pause or resume. Hold OK to return to the menu. After a win or loss tap OK to retry.
- A loop with 1, 2 or 3 stars earns 100, 400 or 900 points. The closed loop becomes your new body. Eat apples for extra length. Touching a star, hitting a wall or closing an empty loop ends the run. Each mode has its own local high score.

## Build

Start with [ESP-IDF 5.5.3](docs/development/engineering/environment-setup.md) for ESP32-C3 and activate the environment. Run either command from the repository root. Copy the merged file before building another variant.

```sh
./tools/validate.sh
STAR_COIL_LANGUAGE=en ./tools/validate.sh
```

The default menu is Chinese. The second command starts in English. Both produce `build/FoloToy-AI-Passport-full.bin`. Read the [flash layout and storage notes](docs/development/engineering/firmware-layout.md) before installing.

The portable [game engine](main/coil.c) is tested by [test_coil.c](tests/test_coil.c). The firmware builds the game and the board drivers only. The original platform examples remain as test fixtures. The hardware baseline comes from [FoloToy AI Passport](https://github.com/FoloToy/ai-passport) under the [MIT license](LICENSE). The 16 px font is a subset of Noto Sans CJK SC Regular, generated with lv_font_conv 1.5.3 from printable ASCII and [these symbols](assets/symbols.txt) under the [SIL Open Font License](assets/OFL.txt).
