# Windows x64 build

Install Visual Studio 2022 with Desktop development with C++ (v143), CMake, Git and Python 3.10+. Open PowerShell in an empty directory.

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
cmake --build build --config Release --parallel 3 -- /p:CL_MPCount=10 /p:MultiProcessorCompilation=true
ctest --test-dir build -C Release --output-on-failure -j 5
python -m pip install PyYAML
python source/scripts/check-zh.py
```

CMake downloads sfl and [OpenGraphics](https://github.com/OpenLoco/OpenGraphics/releases/tag/v0.1.13). The 26.12.1 executable was built at `7dd32ac`. Use tag `v26.12.1` for the original packaging scripts.

Once the original game is installed, you can start OpenLoco-CN with a separate profile.

```powershell
$env:OPENLOCO_CN_USER_DIR = Join-Path $PWD 'test-profile'
.\build\Release\OpenLoco.exe
```

## Packaging

Use a clean build and a new output directory. If the vcpkg cache skipped the OpenAL Soft source downloads, rebuild that port with the binary cache disabled.

```powershell
python source/scripts/package-windows.py --build build --vcpkg vcpkg --output release
```

The script verifies the language files and OpenGraphics objects, removes local paths from unsigned copies of the binaries and writes the Windows ZIP, OpenAL Soft source ZIP and SHA-256 checksums. Test the extracted game with a new profile before publishing.
