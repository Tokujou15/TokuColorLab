# TokuColorLab
TokuColorLab is an OFX plugin that improve VEGAS built-in HSL Adjust, LAB Adjust and Channel Blend.
Color spaces included are HSL, HSV, HSI, Okhsl, Okhsv, Oklab and Oklch.

## Included plugins
* TokuColor HSL Adjust
* TokuColor LAB Adjust
* TokuColor Channel Mixer
### TokuColor HSL Adjust
This Video FX adds HSV, HSI, Okhsl and Okhsv.
Adds map outputs and nothing else to explain.
### TokuColor LAB Adjust
This Video FX replaces CIELAB with Oklab and also adds Oklch.
Adds more options such as locking lightness or show maps.
### TokuColor Channel Mixer
This Video FX brings back HSLA along with adding other color spaces included in both HSL and LAB.

## Tested Environment & Compatibility
* **Host:** VEGAS Pro 17.0 (64-bit)
* **OS:** Windows 10 (64-bit, ver. 22H2)

## Installation
You can find it in the Release tags, download, place the .ofx file into C:\Program Files\Common Files\OFX\Plugins\ and enjoy.

## Usage Notes
* The Video FXs are found in TokuColorLab folder.
* This OFX operates in Oklab / Oklch rather than standard CIELAB for colors to result into an even more uniform perceptual scale.
* Switching "Hue Unit" between degrees and percentage toggles separate sliders for hue so existing keyframe animations don't get reset unexpectedly.
* The standard gain values are at 100.00 by default.
* User should not be surprised by glitches, fails or errors in this first beta.

## Building from Source
### 1. Prerequisites
Compiling this code requires MinGW-g64 (using WinLibs, C++17) and the official OpenFX C Headers from the Academy Software Foundation along with the expected include path.
### 2. Build command:
```cmd g++ -shared -O3 -std=c++17 -static -static-libgcc -static-libstdc++ -Wl,--kill-at -I"TokuColorLab\include\openfx" "TokuColorLab\main.cpp" -o "TokuColorLab\TokuColorLab.ofx" -luser32```
* `-shared`: Indicates the compiler and linker to generate in a shared library.
* `-O3`: Maximum standard optimization.
* `-static-libgcc -static-libstdc++`: Ensures no DLL errors occur while loading the compiled plugin.
### 3. Bundle Folder Layout
The compiled .ofx file must be located at TokuColorLab.ofx.bundle\Contents\Win64\TokuColorLab.ofx

## License & Third-Party Notices
### License
TokuColorLab is licensed under the GNU General Public License v3.0 (GPL v3).
See [LICENSE](LICENSE) for more information.
### Third-Party Notices
* OpenFX effects API: Licensed under the BSD 3-Clause License (Academy Software Foundation / The Foundry).
* Okhsl & Okhsv Color Space + sRGB Gamut Intersection Math: Created by Björn Ottosson (https://bottosson.github.io), available under the MIT License.

See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) for more information.
