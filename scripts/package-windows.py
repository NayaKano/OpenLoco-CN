"""Package the Windows x64 release from a clean MSVC and vcpkg build."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
VERSION = "26.12.1"
VCPKG = "2fb57e1c4738d4b4484d2234c886caf006612222"
OBJECTS_SHA256 = "5af3dbf660ed0e20b9f425a46fbbd618a52a48fe96fa3a4dfea1fdf138950b0a"
RUNTIME = f"OpenLoco-CN-{VERSION}-windows-x64"
OPENAL = "OpenAL-Soft-1.25.2-source"
LICENSES = ("breakpad", "libdisasm", "fmt", "libpng", "openal-soft", "sdl3", "yaml-cpp", "zlib")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(blob):
    return hashlib.sha256(blob).hexdigest()


def clean_pe(path, build_root):
    """Remove the build directory from diagnostic strings in unsigned, read-only PE data."""
    data = path.read_bytes()
    pe = struct.unpack_from("<I", data, 0x3c)[0]
    require(data[pe:pe + 6] == b"PE\0\0\x64\x86", "expected x64 PE")
    sections = struct.unpack_from("<H", data, pe + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    optional = pe + 24
    require(struct.unpack_from("<H", data, optional)[0] == 0x20b, "expected PE32+")
    require(not any(data[optional + 144:optional + 152]), "do not modify signed images")
    directory = optional + opt_size
    for i in range(sections):
        off = directory + i * 40
        if data[off:off + 8].rstrip(b"\0") != b".rdata":
            continue
        size, base = struct.unpack_from("<II", data, off + 16)
        flags = struct.unpack_from("<I", data, off + 36)[0]
        require(not flags & 0x20000000, "unexpected executable section")
        section = data[base:base + size]
        # A CodeView record includes the absolute PDB path by default.
        for match in re.finditer(rb"RSDS.{20}([A-Za-z]:[\\/][^\x00]+\.pdb)\0", section, re.S | re.I):
            full = match[1]
            name = re.split(rb"[\\/]", full)[-1]
            section = section[:match.start(1)] + name.ljust(len(full), b"\0") + section[match.end(1):]
        for prefix in {str(build_root), build_root.as_posix()}:
            for enc in ("utf-8", "utf-16le"):
                old = prefix.encode(enc)
                # Keep all offsets and string lengths intact, including __FILE__ suffixes.
                public = b"OpenLoco-CN\\build\\release-windows"
                width = len(old) // (2 if enc == "utf-16le" else 1)
                new = public[:width].ljust(width, b"_").decode("ascii").encode(enc)
                require(len(new) == len(old), "prefix size mismatch")
                section = section.replace(old, new)
        data = data[:base] + section + data[base + size:]
    require(len(data) == path.stat().st_size, "image length changed")
    for prefix in {str(build_root), build_root.as_posix()}:
        for enc in ("utf-8", "utf-16le"):
            require(prefix.encode(enc) not in data, "unhandled absolute build path")
    return data


def zip_files(out, stem, files):
    target = out / (stem + ".zip")
    with ZipFile(target, "x", compression=ZIP_DEFLATED) as z:
        for name, data in sorted(files.items()):
            require(".." not in name.split("/") and not name.startswith(("/", "\\")), "unsafe archive name")
            info = ZipInfo(stem + "/" + name, date_time=(2026, 12, 31, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, data)
    print(target.name, len(files), "files")
    return target


def openal_source(vcpkg):
    port = vcpkg / "ports/openal-soft"
    recipe = (port / "portfile.cmake").read_text("utf-8")
    files = {"vcpkg-LICENSE.txt": (vcpkg / "LICENSE.txt").read_bytes()}
    for item in port.iterdir():
        if item.is_file() and item.suffix in {".json", ".cmake", ".patch"}:
            files["port/" + item.name] = item.read_bytes()
    for name in ("kcat-openal-soft-1.25.2.tar.gz", "openal-soft-7f9c6de1162b1d4604b9a2f8bcd6c53021566221.patch"):
        blob = (vcpkg / "downloads" / name).read_bytes()
        require(hashlib.sha512(blob).hexdigest() in recipe, "OpenAL input does not match the port")
        files["downloads/" + name] = blob
    for name in ("x64-windows-cn.cmake", "x64-windows-static-v143.cmake"):
        files["triplets/" + name] = (ROOT / "cmake/triplets" / name).read_bytes()
    files["README.txt"] = (f"""OpenAL Soft 1.25.2 for OpenLoco-CN {VERSION}
The original source, COPYING, vcpkg patches, recipe and build triplets are included.
The patch order is given by port/portfile.cmake. The last patch is in downloads/.
No changes were made to OpenAL source beyond this vcpkg recipe.
The packaged DLL has its local PDB path removed. It remains replaceable.

Use Visual Studio 2022 with C++ and git. In PowerShell at this directory, run
git clone https://github.com/microsoft/vcpkg.git vcpkg
git -C vcpkg checkout {VCPKG}
.\\vcpkg\\bootstrap-vcpkg.bat -disableMetrics
New-Item -ItemType Directory -Force vcpkg\\downloads
Copy-Item downloads\\* vcpkg\\downloads
.\\vcpkg\\vcpkg.exe install openal-soft:x64-windows-cn --overlay-triplets=triplets --overlay-ports=port
Use vcpkg\\installed\\x64-windows-cn\\bin\\OpenAL32.dll beside OpenLoco.exe.
Alternatively build from the release tag as described in docs/BUILD.md.
OpenAL Soft is licensed under GNU Library GPL v2 or later. See COPYING inside the tarball.
""").encode()
    return files


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--build", required=True, type=Path)
    parser.add_argument("--vcpkg", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    build, vcpkg = args.build.resolve(), args.vcpkg.resolve()
    require(ROOT.parent == build.parent == vcpkg.parent, "use sibling source, build and vcpkg directories")
    require(subprocess.check_output(["git", "-C", vcpkg, "rev-parse", "HEAD"], text=True).strip() == VCPKG, "wrong vcpkg revision")
    files = {}
    for binary in ("OpenLoco.exe", "OpenAL32.dll"):
        files[binary] = clean_pe(build / "Release" / binary, ROOT.parent)
    for name in ("LICENSE", "CONTRIBUTORS.md", "README.md", "README.en.md", "RELEASE_NOTES.md",
                 "THIRD_PARTY.md", "licenses/OpenGraphics.txt", "docs/BUILD.md", "docs/UPSTREAM.md",
                 "docs/images/regional.png", "docs/images/keys.png", "docs/images/finance.png"):
        files[name] = (ROOT / name).read_bytes()
    for lib in LICENSES:
        files["licenses/" + lib + ".txt"] = (build / "vcpkg_installed/x64-windows-cn/share" / lib / "copyright").read_bytes()
    files["licenses/sfl.txt"] = (build / "_deps/sfl-src/LICENSE.txt").read_bytes()
    for lang in sorted((ROOT / "data/language").glob("*.yml")):
        rel = lang.relative_to(ROOT)
        data = lang.read_bytes()
        require(data == (build / "Release" / rel).read_bytes(), "stale language file " + lang.name)
        files[rel.as_posix()] = data
    archive, = (build / "_deps/openloco_objects-subbuild").rglob("objects.zip")
    require(digest(archive.read_bytes()) == OBJECTS_SHA256, "wrong OpenGraphics input")
    with ZipFile(archive) as z:
        for entry in z.infolist():
            if entry.is_dir():
                continue
            require(entry.filename.lower().endswith(".dat"), "unexpected object")
            rel = "data/objects/" + entry.filename
            data = z.read(entry)
            require(data == (build / "Release" / rel).read_bytes(), "modified object " + rel)
            files[rel] = data
    require(sum(k.startswith("data/objects/") for k in files) == 244, "unexpected number of objects")
    source_files = openal_source(vcpkg)
    source_files["COPYING.txt"] = files["licenses/openal-soft.txt"]
    out = args.output
    out.mkdir(exist_ok=False, parents=True)
    archives = [zip_files(out, RUNTIME, files), zip_files(out, OPENAL, source_files)]
    hashes = "".join(f"{digest(p.read_bytes())}  {p.name}\n" for p in archives)
    (out / "SHA256SUMS.txt").write_text(hashes, encoding="ascii", newline="\n")
    print(hashes)


if __name__ == "__main__":
    main()
