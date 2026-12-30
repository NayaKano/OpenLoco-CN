# OpenLoco-CN

[简体中文](README.md) · [Windows x64 release](https://github.com/NayaKano/OpenLoco-CN/releases/latest) · [Build from source](docs/BUILD.md)

OpenLoco-CN is an unofficial Windows-focused fork of [OpenLoco](https://github.com/OpenLoco/OpenLoco). It starts in Simplified Chinese and keeps the upstream language choices. You need a legally installed copy of **Chris Sawyer’s Locomotion**. The distribution excludes the original game files, soundtrack, saves and system fonts.

## Install and start

1. Install the original game from [Steam](https://store.steampowered.com/app/356430/), [GOG](https://www.gog.com/game/chris_sawyers_locomotion) or another legitimate source.
2. Extract the complete [Windows x64 archive](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/OpenLoco-CN-26.12.1-windows-x64.zip) to its own folder. Keep `OpenLoco.exe`, `OpenAL32.dll` and `data` together. The automatic GitHub source archives require a build.
3. Run `OpenLoco.exe`. If detection fails, choose the original game directory containing `Data\g1.DAT`, `ObjData` and `Scenarios`.
4. For English, open **选项** at the top right, select the globe tab and choose English (UK) or English (US) in the first menu. Use the monitor tab to adjust UI scaling. For Chinese text, install Windows Simplified Chinese fonts if necessary and restart the application.

![Language and currency controls](docs/images/regional.png)

## Controls and compatibility

W/A/S/D and the arrow keys pan the map. Enter rotates clockwise. Shift + Enter rotates counterclockwise. Page Down zooms in and Page Up zooms out. Shift + W/A/S/D open water, airports, stations and docks respectively. Use Options → Controls → Keyboard shortcuts to rebind keys. Left Ctrl + S takes a screenshot. Save your game from the disk menu.

The text fields support IME commits, paste, cursor movement and deletion by encoded character. Field limits remain byte-based. Most Chinese characters take three bytes. Names using the extension may not display correctly in other engines. Previously lost question marks cannot be reconstructed. Historic news, user names and custom object text can retain their original language.

## Upgrade and roll back

The Windows profile defaults to `%APPDATA%\OpenLoco-CN`. It contains `openloco.yml` and, by default, `save` and `screenshots`. Set `OPENLOCO_CN_USER_DIR` to an absolute directory for a separate profile.

Close the game and back up the profile and any custom save directory. Extract each version to a fresh directory. Test copies of your saves and keep the required custom objects. To roll back, use the earlier executable, matching profile and backed-up saves. The Windows binaries are unsigned. Verify the ZIP with `Get-FileHash -Algorithm SHA256` and the [published hashes](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/SHA256SUMS.txt).

## Credits

Based on [OpenLoco 9ef2cd2](https://github.com/OpenLoco/OpenLoco/commit/9ef2cd2909b7eddf59701d6edda7e40af264449b), 17 commits after [v26.12](https://github.com/OpenLoco/OpenLoco/releases/tag/v26.12). Version 26.12.1 identifies this fork. This independent project is unaffiliated with the game developer, publisher and upstream team. Original assets and trademarks remain with their respective owners.

[MIT license](LICENSE) · [Upstream contributors](CONTRIBUTORS.md) · [Third-party notices](THIRD_PARTY.md) · [Release notes](RELEASE_NOTES.md) · [Validation](https://github.com/NayaKano/OpenLoco-CN/blob/main/docs/QA.md)
