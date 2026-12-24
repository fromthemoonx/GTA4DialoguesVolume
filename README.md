# GTA4DialoguesVolume

Adds a dialogue volume slider to the Audio menu of **GTA IV: The Complete Edition**.
In the original game the SFX slider also lowers the voices.

| Slider | What it changes |
| --- | --- |
| SFX Level | Effects only: cars, weapons, ambience |
| Music Level | Music, as before |
| Dialogue Level | Street, mission and phone voices, and cutscenes |

- Each slider works on its own: dialogue can be heard with SFX at 0.
- Dialogue at 10 sounds as it did in the original game with SFX at 10.

Cutscenes change as a whole, with their music and effects. Set `Cutscenes=0` to leave them on the SFX slider.
Tested in GTA IV. The Lost and Damned and The Ballad of Gay Tony have not been tested yet.

## Install

Made for game version **1.2.0.59**, the latest version of The Complete Edition as of December 2026. It came out in early
2023 and is the one Steam installs today (build 14009960, live since 11 June 2024).

To check yours, right-click `GTAIV.exe` > Properties > Details > File version. On a version it does not recognise, the plugin
stays off. Older versions, such as a game downgraded to 1.0.8.0 or 1.0.7.0, are not supported.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix) already includes it.
2. Download the zip from [Releases](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/latest) and extract it into
   the folder that has `GTAIV.exe`. Or copy the two files from [`plugins`](plugins) into the game's `plugins` folder.

To uninstall, delete the `GTA4DialoguesVolume` files from `plugins`.

The slider's name, the cutscenes and an extra boost can be changed in `GTA4DialoguesVolume.ini`.
If something does not work, look at `GTA4DialoguesVolume.log` in the same folder.

## How it works

- The game plays voices through the SFX volume, and most cannot be raised above their normal level to make up for it.
  So that volume follows the higher of the two sliders, and each sound is lowered to its own.
- The slider is added while the game runs. No game files are changed.
- Its value is kept in `GTA4DialoguesVolume.ini`, not in the game's settings or saves.

## Credits

Game structures and code patterns: [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix).

## License

[GPL-3.0](LICENSE). The source code is in [`src`](src).
