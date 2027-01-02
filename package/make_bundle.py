"""One release zip with SDL3 and the four satellite libraries.

Run after package\\make_dist.py and addons\\make_dist.py: it merges their trees in dist\\.
"""
import os
import shutil
import zipfile

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
dist = os.path.join(root, "dist")
name = "sdl3-os2-3.4.22-a7"
out = os.path.join(dist, name)
shutil.rmtree(out, ignore_errors=True)

shutil.copytree(os.path.join(dist, "sdl3-3.4.22-os2-a7"), out)
os.rename(os.path.join(out, "README.os2.txt"), os.path.join(out, "README-SDL3.txt"))
os.rename(os.path.join(out, "LICENSE.txt"), os.path.join(out, "LICENSE-SDL3.txt"))

for tree, short in (("sdl3_image-3.4.10-os2-a1", "image"), ("sdl3_ttf-3.2.2-os2-a1", "ttf"),
                    ("sdl3_mixer-3.2.6-os2-a2", "mixer"), ("sdl3_net-3.2.0-os2-a1", "net")):
    src = os.path.join(dist, tree)
    for sub in ("bin", "lib", "include", "src"):
        if os.path.isdir(os.path.join(src, sub)):
            shutil.copytree(os.path.join(src, sub), os.path.join(out, sub), dirs_exist_ok=True)
    for f in os.listdir(src):
        stem, ext = os.path.splitext(f)
        if ext == ".txt":
            new = {"README.os2": "README-SDL3_%s" % short, "LICENSE": "LICENSE-SDL3_%s" % short}.get(stem, stem)
            shutil.copy(os.path.join(src, f), os.path.join(out, new + ".txt"))

readme = """SDL 3 for OS/2 and ArcaOS - 3.4.22 alpha 7, with the satellite libraries
https://github.com/OS2World/LIB-SDL3-os2

  bin\\sdl3.dll      SDL 3.4.22
  bin\\sdl3img.dll   SDL3_image 3.4.10
  bin\\sdl3ttf.dll   SDL3_ttf 3.2.2                        needs RPM freetype
  bin\\sdl3mix.dll   SDL3_mixer 3.2.6 (libxmp built in)
  bin\\sdl3net.dll   SDL3_net 3.2.0                        needs RPM libcx

OpenGL needs OSMesa8.dll (Mesa for OS/2), which is not included.

All need the libc and libgcc RPMs.  Put the DLLs in a LIBPATH directory or beside your program.
lib\\ has the import libraries (.a for GCC, .lib OMF), include\\ the headers, samples\\ a
small program, src\\ the OS/2 changes as patches.  Build your programs with -mstackrealign.

See the README-*.txt files for details.  This is ALPHA software, tried on ArcaOS in a
virtual machine only, not on real hardware.
"""
open(os.path.join(out, "README.txt"), "w", newline="\r\n").write(readme)

archive = out + ".zip"
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for folder, _, files in os.walk(out):
        for f in sorted(files):
            path = os.path.join(folder, f)
            z.write(path, os.path.relpath(path, dist))
    print(len(z.namelist()), "files ->", archive)
