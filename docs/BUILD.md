# Windows x64 build

Use Windows x64, Visual Studio 2022 with Desktop development with C++ and v143, a recent CMake (3.26 or newer recommended), Git, Python 3.10+ and PyYAML. Build in a new working directory with sibling source, build and vcpkg folders. Run these commands from PowerShell.

```powershell
git clone --branch v26.12.1 https://github.com/NayaKano/OpenLoco-CN.git source
git clone https://github.com/microsoft/vcpkg.git vcpkg
git -C vcpkg checkout 2fb57e1c4738d4b4484d2234c886caf006612222
.\vcpkg\bootstrap-vcpkg.bat -disableMetrics
$base = $PWD.Path.Replace('\','/')
cmake -S source -B build -G "Visual Studio 17 2022" -A x64 `
  "-DVCPKG_ROOT=$base/vcpkg" `
  "-DVCPKG_OVERLAY_TRIPLETS=$base/source/cmake/triplets" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-cn -DCMAKE_CONFIGURATION_TYPES=Release
cmake --build build --config Release --parallel 3 -- /p:CL_MPCount=10 /p:MultiProcessorCompilation=true
ctest --test-dir build -C Release --output-on-failure -j 5
python -m pip install PyYAML
python source/scripts/check-zh.py
```

Stop on errors. CMake fetches sfl 2.2.1 and [OpenGraphics 0.1.13](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13). The object archive is pinned by SHA-256. The overlay triplet builds a replaceable OpenAL Soft DLL. A build made from the release tag can show a different short Git revision than the packaged binary. The binary was compiled at `7dd32ac`. Subsequent commits in this release only add distribution tooling, documentation and validation records.

To run with a separate profile, install the original game and execute the following in the same PowerShell session.

```powershell
$env:OPENLOCO_CN_USER_DIR = Join-Path $PWD 'test-profile'
.\build\Release\OpenLoco.exe
```

## Packaging

Use a clean build, a fresh output directory, a standard vcpkg downloads folder and an unmodified checkout of both repositories. The packaging script checks the source inputs for OpenAL Soft. If a shared binary cache skipped those downloads, rebuild the dependency from the pinned port with the vcpkg binary cache disabled for this build.

```powershell
python source/scripts/package-windows.py --build build --vcpkg vcpkg --output release
```

The packager uses an allowlist. It compares every distributed object byte-for-byte with the pinned OpenGraphics ZIP, checks that interface language files match the source, includes runtime licenses and collects the OpenAL Soft source archive, recipe and patches. For unsigned binaries it removes local PDB paths and normalises build-root strings in read-only diagnostic data. It refuses signed binaries and never edits the build output. Validate the resulting archive from a new directory and profile before distributing it.

For an independent release, inspect the complete source history, notices, file list, archive paths, PE metadata and any new screenshots. Test native Chinese input, language switching, panning, rotation, station construction, operating revenue, save and reload on Windows. Never distribute game data, personal profiles, local logs or installed fonts.
