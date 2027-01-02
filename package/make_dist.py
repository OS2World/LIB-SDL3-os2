"""Assemble the release tree and zip it.  Run after build.cmd and package\\make_libs.cmd."""
import os
import shutil
import zipfile

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
name = "sdl3-3.4.22-os2-a7"
dist = os.path.join(root, "dist")
tree = os.path.join(dist, name)
shutil.rmtree(tree, ignore_errors=True)


def put(src, dst, crlf=False):
    src = os.path.join(root, src)
    dst = os.path.join(tree, dst)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if crlf:
        data = open(src, "rb").read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        open(dst, "wb").write(data)
    else:
        shutil.copyfile(src, dst)


put("sdl3.dll", "bin/sdl3.dll")
put("package/out/sdl3.a", "lib/sdl3.a")
put("package/out/sdl3.lib", "lib/sdl3.lib")
put("package/sdl3.pc", "lib/pkgconfig/sdl3.pc")
for header in sorted(os.listdir(os.path.join(root, "sdl3/include/SDL3"))):
    if header.endswith(".h"):
        put("sdl3/include/SDL3/" + header, "include/SDL3/" + header)
put("package/hello.c", "samples/hello.c", crlf=True)
put("package/build_hello.cmd", "samples/build_hello.cmd", crlf=True)
put("os2-sdl3.patch", "src/os2-sdl3.patch")
put("upstream-sdl3/LICENSE.txt", "LICENSE.txt", crlf=True)
put("package/README.os2.txt", "README.os2.txt", crlf=True)

archive = os.path.join(dist, name + ".zip")
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for folder, _, files in os.walk(tree):
        for f in sorted(files):
            path = os.path.join(folder, f)
            z.write(path, os.path.relpath(path, dist))
    print(len(z.namelist()), "files ->", archive, )
