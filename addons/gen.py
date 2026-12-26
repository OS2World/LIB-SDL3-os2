"""Write <lib>.mk and <lib>.def for the SDL3 satellite libraries.

Export ordinals follow the order of upstream's .sym version script.  DLL names are limited to
8 characters on OS/2: sdl3img, sdl3ttf, sdl3mix, sdl3net.
"""
import glob
import os
import re
import sys
import time

here = os.path.dirname(os.path.abspath(__file__))
os.chdir(here)

LIBS = {
    "image": dict(
        dll="sdl3img", version="3.4.10", sym="SDL_image", prefix="IMG_",
        desc="SDL_image 3 for OS/2",
        src=["image/src/*.c"], exclude=["IMG_WIC.c"],
        cflags="-Iimage/include -Iimage/src -DUSE_STBIMAGE " +
               " ".join("-DLOAD_%s" % f for f in "ANI BMP GIF JPG LBM PCX PNG PNM QOI SVG TGA XCF XPM XV".split()) +
               " " + " ".join("-DSAVE_%s=1" % f for f in "ANI BMP GIF JPG PNG TGA".split()),
        ldlibs=""),
    "ttf": dict(
        dll="sdl3ttf", version="3.2.2", sym="SDL_ttf", prefix="TTF_",
        desc="SDL_ttf 3 for OS/2",
        src=["ttf/src/*.c"], exclude=[],
        cflags="-Ittf/include -Ittf/src -IC:/usr/include/freetype2",
        ldlibs="-lfreetype"),
    "mixer": dict(
        dll="sdl3mix", version="3.2.6", sym="SDL_mixer", prefix="MIX_",
        desc="SDL_mixer 3 for OS/2",
        src=["mixer/src/*.c", "mixer/src/timidity/*.c"], exclude=[],
        cflags="-Imixer/include -Imixer/src " +
               " ".join("-DDECODER_%s" % d for d in
                        "WAV AIFF VOC AU FLAC_DRFLAC MP3_DRMP3 OGGVORBIS_STB MIDI_TIMIDITY MOD_XMP".split()) +
               " -Imixer/external/libxmp/include -DLIBXMP_STATIC",
        xmp="mixer/external/libxmp",
        ldlibs=""),
    "net": dict(
        dll="sdl3net", version="3.2.0", sym="SDL_net", prefix="NET_",
        desc="SDL_net 3 for OS/2",
        src=["net/src/SDL_net.c"], exclude=[],
        cflags="-Inet/include -Inet/src -DHAVE_GETIFADDRS",
        ldlibs="-lcx"),
}

stamp = time.strftime("%d %b %Y %H:%M:%S")
for name, lib in LIBS.items():
    srcs = []
    for pattern in lib["src"]:
        srcs += sorted(p.replace("\\", "/") for p in glob.glob(pattern)
                       if os.path.basename(p) not in lib["exclude"])
    xmp = lib.get("xmp")
    if xmp:     # libxmp, linked in statically: same file lists as its CMake build
        lists = open(xmp + "/cmake/libxmp-sources.cmake").read()
        for block in ("LIST", "LIST_PROWIZARD", "LIST_DEPACKERS"):
            body_ = re.search(r"set\(LIBXMP_SRC_%s\s+(.*?)\)" % block, lists, re.S).group(1)
            srcs += [xmp + "/" + f for f in body_.split()]
    sym = open("%s/src/%s.sym" % (name, lib["sym"])).read()
    body = sym.split("global:", 1)[1].split("local:", 1)[0]
    names = re.findall(r"\b(%s\w+)\s*;" % lib["prefix"], body)
    if not names or len(names) != len(set(names)):
        sys.exit("bad export list for " + name)
    dll = lib["dll"]
    with open(dll + ".def", "w", newline="\n") as f:
        f.write("LIBRARY %s INITINSTANCE TERMINSTANCE\n" % dll.upper())
        f.write("DESCRIPTION '@#OS2World:%s#@##1## %s      OS2World::::::@@%s'\n" % (lib["version"], stamp, lib["desc"]))
        f.write("DATA MULTIPLE NONSHARED\nEXPORTS\n")
        for i, n in enumerate(names, 1):
            f.write("  _%s @%d\n" % (n, i))
    with open(name + ".mk", "w", newline="\n") as f:
        f.write("CC = gcc\n")
        f.write("CFLAGS = -O2 -mstackrealign -std=gnu99 -Wall -Wno-pointer-sign -Wno-unused-local-typedefs "
                "-Wno-unused-function -I../sdl3/include %s\n" % lib["cflags"])
        f.write("OBJS = %s\n\n" % " \\\n  ".join(s[:-2] + ".o" for s in srcs))
        f.write("%s.dll: $(OBJS) %s.def\n" % (dll, dll))
        f.write("\t$(CC) -Zdll -Zomf -Zhigh-mem -Zmap -o $@ $(OBJS) %s.def ../package/out/sdl3.a %s\n\n" % (dll, lib["ldlibs"]))
        if xmp:     # its own headers only: names such as common.h would otherwise clash
            f.write("%s/src/%%.o: %s/src/%%.c\n\t$(CC) -O2 -mstackrealign -std=gnu99 -Wall -Wno-unused-function "
                    "-D_REENTRANT -DLIBXMP_STATIC -DHAVE_MKSTEMP -DHAVE_FNMATCH -DHAVE_UMASK "
                    "-I%s/include -I%s/src -c -o $@ $<\n\n" % (xmp, xmp, xmp, xmp))
        f.write("%.o: %.c\n\t$(CC) $(CFLAGS) -c -o $@ $<\n")
    print(name, len(srcs), "sources,", len(names), "exports")
