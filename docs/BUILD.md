# Windows x64 build

Requires Visual Studio 2022 (Desktop development with C++, v143), CMake 3.22+, Git and Python 3.10+.

## Build and test

Start in an empty directory in PowerShell.

```powershell
git clone https://github.com/NayaKano/OpenLoco-CN.git source
git clone https://github.com/microsoft/vcpkg.git vcpkg
git -C vcpkg checkout 2fb57e1c4738d4b4484d2234c886caf006612222
.\vcpkg\bootstrap-vcpkg.bat -disableMetrics
$base = $PWD.Path.Replace('\','/')
cmake -S source -B build -G "Visual Studio 17 2022" -A x64 `
  "-DVCPKG_ROOT=$base/vcpkg" `
  "-DVCPKG_OVERLAY_TRIPLETS=$base/source/cmake/triplets" `
  -DVCPKG_TARGET_TRIPLET=x64-windows-cn -DCMAKE_CONFIGURATION_TYPES=Release
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
python -m pip install PyYAML
python source/scripts/check-zh.py
```

With the original game installed, run the build with a separate profile.

```powershell
$env:OPENLOCO_CN_USER_DIR = Join-Path $PWD 'test-profile'
.\build\Release\OpenLoco.exe
```

## Packaging

Use a clean build and a new output directory. If the OpenAL Soft sources are missing from `vcpkg/downloads`, rebuild the port with binary caching disabled.

```powershell
python source/scripts/package-windows.py --build build --vcpkg vcpkg --output release
```

The script checks language files and [OpenGraphics objects](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13), strips local build paths and writes the Windows ZIP, OpenAL Soft source ZIP and `SHA256SUMS.txt`.

**26.12.1** · [Published binary source](https://github.com/NayaKano/OpenLoco-CN/commit/7dd32ac3ce787e71cd4f80bd444768d44605fc5f) · [Packaging script](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/scripts/package-windows.py) · [Test results](https://github.com/NayaKano/OpenLoco-CN/blob/v26.12.1/docs/QA.md)
