# Extreme Tux Racer: Vita Edition

Extreme Tux Racer, the downhill racing game starring Tux the penguin, ported to PS Vita. This port includes various QoL improvements to make the game more comfortable to play and navigate on the Vita, as well as additional content, achievements and unlockables.

**This port is vibecoded**: the porting work was written with an AI (Claude, by Anthropic). It comes with no warranty.

## Install

You need a PS Vita or PS TV with HENkaku/Ensō and `libshacccg.suprx` in `ur0:data/`.

1. From [Releases](../../releases/latest), download `ExtremeTuxRacer.vpk` and `ExtremeTuxRacer-data.zip`.
2. Install the VPK with VitaShell.
3. Extract the zip and copy the `ExtremeTuxRacer` folder into `ux0:data/`.

When you update, install the new VPK. If the game says the data is old, copy the folder from the new zip as well.
Your saves are in `ux0:data/ExtremeTuxRacer/`, next to the `data` folder, and copying new data does not touch them.

## Controls

| Action | Input |
|---|---|
| Steer | left stick, D-pad or tilting the console |
| Push / brake | stick or D-pad up / down |
| Jump | hold X, then release |
| Tricks (in the air) | hold Square + stick, D-pad or tilt |
| Pause / quit race | START / SELECT |
| Show FPS | Triangle |
| Menus | stick, D-pad or touch; X confirms, O goes back |

## Version and changes

Based on **Extreme Tux Racer 0.6 "Bunny Hill"**, using the SDL2 fork by [RKSimon](https://github.com/RKSimon/extremetuxracer).

Brought back from the later official releases (0.7 and 0.8 series): the extra courses and cups, the Beastie character and the higher resolution skies.

Changes made for this edition:

- PS Vita port: rendering through vitaGL, 960x544, controls for stick, D-pad, motion sensor and touch screen.
- Faster drawing of terrain, trees, snow and track marks, and lower memory use for fonts.
- Redesigned menus: player and character selection, course, event and cup race screens, pause menu, settings, help and credits.
- Free race (formerly Practice) with course wrap-around; in cups, the next race starts on its own and leaving asks for confirmation.
- Tricks in the air, and tilt steering that can be turned off.
- 12 in-game achievements.
- Optional extra characters, off by default: a lovebird (Pablo), a maltipoo (Kirby) and a cat (Esli).
- Three unlockable Tux reskins: Champion, Unbeatable and Golden.
- 14 languages: English, Italian, Spanish, Brazilian Portuguese, French, German, Polish, Slovene, Dutch, Swedish, Finnish, Danish, Turkish and Russian. Corrections are welcome.
- LiveArea, logo and an on-console manual.

## Building

The VPK and the data zip are built by GitHub Actions with [VitaSDK](https://vitasdk.org); see `.github/workflows/build.yml`. With VitaSDK and the libraries listed there:

```
cmake -S . -B build && cmake --build build
```

## Credits

- **Tux Racer**: Jasmin F. Patry and Sunspire Studios (Eric Hall, Jasmin Patry, Mark Riddell, Patrick Gilhuly, Rick Knowles, Vincent Ma).
- **Planet Penguin Racer**: Volker Ströbel and contributors.
- **Extreme Tux Racer**: the ETR Team (Steven Bell, Kristian Picon, Nicosmos, R. Niehoff and others).
- **Music**: Grady O'Connell, Kristian Picon, Karl Schroeder, Joseph Toscano.
- **Graphics**: Nicosmos (logo, HUD, interface), Kristian Picon (objects, skies, characters).
- **Courses**: their creators, as listed in the game.
- **Tux**: Larry Ewing. **Quadtree algorithm**: Ulrich Thatcher.
- **Fonts**: Paper Cuts by Daniel Poeira, adapted by the ETR Team; GNU FreeFont.
- **SDL2 port of ETR 0.6**: [RKSimon](https://github.com/RKSimon/extremetuxracer).
- **[vitaGL](https://github.com/Rinnegatamante/vitaGL)** and vitaShaRK: Rinnegatamante and contributors.
- **[VitaSDK](https://vitasdk.org)** and the SDL2, FreeType and other libraries it provides.
- **PS Vita version**: tuttoinunavolta.

The full in-game list is in `data/credits.lst`.

## License

The game, its data and the original code are released under the **GNU GPL, version 2 or later** (`COPYING`), by their respective authors. This edition is distributed under the **GNU GPL version 3** (`LICENSE`), as the "or later" clause allows, because it links with vitaGL (LGPL v3). The complete source code of every release is in this repository.

This is an unofficial fan port, not affiliated with Sony.
