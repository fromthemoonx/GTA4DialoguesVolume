# GTA4DialoguesVolume

Adds a dialogue volume slider to the Audio menu of **GTA IV: The Complete Edition**.
In the original game the SFX slider also lowers the voices.

![The Dialogue Level slider in the Audio menu](images/audio-menu.jpg)

| Slider | What it changes |
| --- | --- |
| SFX Level | Effects only: cars, weapons, ambience |
| Music Level | Music, as before |
| Dialogue Level | Street, mission and phone voices, and cutscenes |

- Each slider works on its own: dialogue can be heard with SFX at 0.
- Dialogue at 10 sounds as it did in the original game with SFX at 10.

Cutscenes change as a whole, with their music and effects. Set `Cutscenes=0` to leave them on the SFX slider.

## Install

| Game version | Download |
| --- | --- |
| 1.2.0.59, the one Steam installs today | [Latest release](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/latest) |
| 1.0.8.0 | [v1.1.0 for 1.0.8.0](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/tag/v1.1.0-gta-1.0.8.0) |
| 1.0.7.0 | [v1.1.0 for 1.0.7.0](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/tag/v1.1.0-gta-1.0.7.0) |
| 1.0.4.0 | [v1.1.0 for 1.0.4.0](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/tag/v1.1.0-gta-1.0.4.0) |

To check yours, right-click `GTAIV.exe` > Properties > Details > File version. On a version it does not recognise, the plugin
stays off.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix) already includes it.
2. Download the zip for your game version and extract it into the folder that has `GTAIV.exe`.
   On 1.2.0.59 you can also copy the two files from [`plugins`](plugins) into the game's `plugins` folder.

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
