# GTA4DialoguesVolume

If your hearing sucks, like mine does, and you can't hear shit what the characters are saying: well this mod is for you

Adds a dialogue volume slider to the Audio menu of **GTA IV: The Complete Edition**.
Without it, voices and effects share the SFX slider.

![The Dialogue Level slider in the Audio menu](images/audio-menu.jpg)

| Slider | What it changes |
| --- | --- |
| SFX Level | Effects only: cars, weapons, ambience |
| Music Level | Music, as before |
| Dialogue Level | Street, mission and phone voices, and cutscenes |

- Each slider works on its own: dialogue can be heard with SFX at 0.
- Dialogue at 10 sounds as it did in the original game with SFX at 10. It starts at 9.
- In cutscenes the slider changes everything: voices, music and effects.

## Install

Works on game versions **1.2.0.59** (the one Steam installs today), **1.0.8.0** and **1.0.7.0**.
To check yours, right-click `GTAIV.exe` > Properties > Details > File version.

1. Install an ASI loader, such as [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
   Skip this if you have [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix), which already includes it.
2. Download the zip from [Releases](https://github.com/fromthemoonx/GTA4DialoguesVolume/releases/latest).
3. Extract it into the folder that has `GTAIV.exe`.

To update, extract the new zip over the old files. Keep your own `GTA4DialoguesVolume.ini` if you changed it.
To uninstall, delete the `GTA4DialoguesVolume` files from the game's `plugins` folder.

## Settings

Open `GTA4DialoguesVolume.ini` in the `plugins` folder to change the slider's name, leave cutscenes on the SFX slider or make
voices louder than the game's maximum. Changes apply the next time the game starts.

## How it works

- The game plays voices through the SFX volume, and most cannot be raised above their normal level to make up for it.
  So that volume follows the higher of the two sliders, and each sound is lowered to its own.
- The slider is added while the game runs. No game files are changed.
- Its value is kept in `GTA4DialoguesVolume.ini`, not in the game's settings or saves.

## If it does not work

Look at `GTA4DialoguesVolume.log` in the `plugins` folder and share it. On a game version it does not recognise, the plugin stays off.

## Credits

Game structures and code patterns: [FusionFix](https://github.com/ThirteenAG/GTAIV.EFLC.FusionFix).

## License

[GPL-3.0](LICENSE). The source code is in [`src`](src).
