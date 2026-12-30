# Attribution and third-party components

OpenLoco-CN is an unofficial fork of [OpenLoco](https://github.com/OpenLoco/OpenLoco). The original [MIT notice](LICENSE) and [contributors](CONTRIBUTORS.md) are retained. The source, assets and marks of Chris Sawyer’s Locomotion remain the property of their respective owners. The original commercial game, recordings, private saves and system fonts are excluded.

The Windows distribution contains the following runtime components. The named notices are included in the ZIP under `licenses`. The source tree obtains dependency notices from the pinned build inputs.

| Component | Version | Notice in the Windows ZIP |
| --- | --- | --- |
| [OpenGraphics](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13) | 0.1.13 | OpenGraphics.txt, MIT. Only the 244 files in its published objects archive are included. |
| [sfl](https://github.com/slavenf/sfl-library) | 2.2.1 | sfl.txt |
| [SDL](https://github.com/libsdl-org/SDL) | 3.4.20 | sdl3.txt |
| [OpenAL Soft](https://github.com/kcat/openal-soft/tree/1.25.2) | 1.25.2 | openal-soft.txt |
| [libpng](https://github.com/pnggroup/libpng) | 1.6.59 | libpng.txt |
| [zlib](https://github.com/madler/zlib) | 1.4 | zlib.txt |
| [yaml-cpp](https://github.com/jbeder/yaml-cpp) | 0.9.0 | yaml-cpp.txt |
| [fmt](https://github.com/fmtlib/fmt) | 12.2.1 | fmt.txt |
| [Breakpad](https://chromium.googlesource.com/breakpad/breakpad/) | 2024-02-16 | breakpad.txt |
| libdisasm | 0.23 | libdisasm.txt |

## OpenAL Soft

This build uses the dynamically linked `OpenAL32.dll`, distributed under the [GNU Library General Public License, version 2 or later](https://github.com/kcat/openal-soft/blob/1.25.2/COPYING). See `licenses/openal-soft.txt` for its notices and license. You may modify or replace the library and reverse-engineer the executable to debug such modifications. Preserve the compatible x64 interface, close the game and replace the DLL next to the executable.

[Matching source and build inputs](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/OpenAL-Soft-1.25.2-source.zip) include the original source tarball, all port patches, the vcpkg recipe, triplets and rebuild instructions. The port is pinned to [vcpkg 2fb57e1](https://github.com/microsoft/vcpkg/tree/2fb57e1c4738d4b4484d2234c886caf006612222/ports/openal-soft). Packaging removes the local PDB directory from the DLL. See [build instructions](docs/BUILD.md) for the application and the complete build process.
