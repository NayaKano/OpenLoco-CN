# Third-party notices

OpenLoco-CN is an unofficial fork of [OpenLoco](https://github.com/OpenLoco/OpenLoco), released under the [MIT license](../LICENSE). See the [OpenLoco contributors](https://github.com/NayaKano/OpenLoco-CN/blob/main/CONTRIBUTORS.md). Chris Sawyer’s Locomotion and its assets belong to their respective owners.

The Windows ZIP includes the following notices in `licenses/`.

| Component | Version | Notice in the Windows ZIP |
| --- | --- | --- |
| [OpenGraphics](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13) | 0.1.13 | OpenGraphics.txt (MIT) |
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

The game links dynamically to `OpenAL32.dll` under the [GNU Library General Public License, version 2 or later](https://github.com/kcat/openal-soft/blob/1.25.2/COPYING). You may modify or replace the library and reverse-engineer the executable to debug those modifications. Close the game before replacing the DLL with a compatible x64 build.

The [source archive](https://github.com/NayaKano/OpenLoco-CN/releases/download/v26.12.1/OpenAL-Soft-1.25.2-source.zip) includes the original source, patches, [vcpkg recipe](https://github.com/microsoft/vcpkg/tree/2fb57e1c4738d4b4484d2234c886caf006612222/ports/openal-soft), triplets and rebuild instructions. Packaging removes the local PDB directory from the DLL.
