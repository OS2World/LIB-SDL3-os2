"""Write sdl3.def from SDL's dynapi list.

Ordinals follow the order of SDL_dynapi_procs.h.  Upstream only appends to that list, so an
ordinal keeps its meaning in later versions and old programs keep working.
"""
import os
import re
import sys
import time

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
procs = open(os.path.join(root, "sdl3/src/dynapi/SDL_dynapi_procs.h")).read()
names = [n for n in re.findall(r"^SDL_DYNAPI_PROC\([^,]+,\s*(\w+)", procs, re.M) if n != "JNI_OnLoad"]
if len(names) != len(set(names)):
    sys.exit("duplicate names in SDL_dynapi_procs.h")

version = "3.4.22"
stamp = sys.argv[1] if len(sys.argv) > 1 else time.strftime("%d %b %Y %H:%M:%S")
# BLDLEVEL string
# the build-level reader needs a date, a time and a build machine
desc = "@#OS2World:%s#@##1## %s      OS2World::::::@@Simple DirectMedia Layer 3 for OS/2" % (version, stamp)

lines = ["LIBRARY SDL3 INITINSTANCE TERMINSTANCE",
         "DESCRIPTION '%s'" % desc,
         "DATA MULTIPLE NONSHARED",
         "EXPORTS"]
lines += ["  _%s @%d" % (n, i) for i, n in enumerate(names, 1)]
open(os.path.join(root, "sdl3.def"), "w", newline="\n").write("\n".join(lines) + "\n")
print(len(names), "exports")
