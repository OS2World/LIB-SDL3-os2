"""Zip each satellite library.  Run after build.cmd <lib> and make_libs.cmd."""
import os
import shutil
import zipfile

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(here)
dist = os.path.join(root, "dist")

LIBS = [("image", "SDL3_image", "3.4.10", "sdl3img", "Image loading and saving.  Built in decoders: ANI BMP GIF JPG LBM PCX PNG\n"
         "PNM QOI SVG TGA XCF XPM XV.  Saving: BMP GIF JPG PNG TGA.  TIFF, WebP, AVIF and JXL are not included.",
         "Needs: SDL3."),
        ("ttf", "SDL3_ttf", "3.2.2", "sdl3ttf", "TrueType text rendering on FreeType.  HarfBuzz shaping and color emoji SVG are not included.",
         "Needs: SDL3 and FreeType (RPM freetype)."),
        ("mixer", "SDL3_mixer", "3.2.6", "sdl3mix", "Audio mixing.  Decoders: WAV AIFF AU VOC MP3 FLAC Ogg-Vorbis, and tracker modules (MOD, XM,\n"
         "S3M, IT and others) through libxmp, which is built into the DLL.  MIDI is built in but needs\n"
         "GUS patches and a timidity.cfg (TIMIDITY_CFG).  Opus and WavPack are not included.",
         "Needs: SDL3."),
        ("net", "SDL3_net", "3.2.0", "sdl3net", "TCP and UDP networking.  IPv4 only: the OS/2 TCP/IP stack has no IPv6.\n"
         "Host names are resolved through libcx; ETC must be set, as CONFIG.SYS normally does.",
         "Needs: SDL3 and libcx (RPM libcx).")]

for key, title, version, dll, about, needs in LIBS:
    alpha = 2 if key == "mixer" else 1
    name = "%s-%s-os2-a%d" % (title.lower(), version, alpha)
    tree = os.path.join(dist, name)
    shutil.rmtree(tree, ignore_errors=True)
    for sub in ("bin", "lib", "include/" + title):
        os.makedirs(os.path.join(tree, sub))
    shutil.copy(os.path.join(here, dll + ".dll"), os.path.join(tree, "bin"))
    for ext in ("a", "lib"):
        shutil.copy(os.path.join(here, "out", dll + "." + ext), os.path.join(tree, "lib"))
    inc = os.path.join(here, key, "include", title)
    for h in os.listdir(inc):
        shutil.copy(os.path.join(inc, h), os.path.join(tree, "include", title))
    shutil.copy(os.path.join(here, "upstream-" + key, "LICENSE.txt"), tree)
    text = ("%s %s for OS/2 and ArcaOS - alpha %d\n\n%s\n\n%s\n\n"
            "Link with lib\\%s.a (GCC) after adding include\\ to the include path; put bin\\%s.dll on the LIBPATH.\n"
            "Tried on ArcaOS in a virtual machine only.\n" % (title, version, alpha, about, needs, dll, dll))
    open(os.path.join(tree, "README.os2.txt"), "w", newline="\r\n").write(text)
    if key == "mixer":  # libxmp (MIT) is linked into the DLL
        shutil.copy(os.path.join(here, "mixer/external/libxmp/docs/COPYING"), os.path.join(tree, "LICENSE-libxmp.txt"))
    if key == "net":    # the only library with changed sources
        os.makedirs(os.path.join(tree, "src"))
        shutil.copy(os.path.join(root, "os2-sdl3net.patch"), os.path.join(tree, "src"))
    archive = tree + ".zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for folder, _, files in os.walk(tree):
            for f in sorted(files):
                path = os.path.join(folder, f)
                z.write(path, os.path.relpath(path, dist))
        print(len(z.namelist()), "files ->", os.path.basename(archive))
