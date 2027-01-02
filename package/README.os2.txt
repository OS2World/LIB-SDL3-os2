SDL 3.4.22 for OS/2 and ArcaOS - alpha 7
========================================

Simple DirectMedia Layer 3 (https://libsdl.org), ported to OS/2.  This is an ALPHA: the list
under "Status" says what has and has not been tried.

Requirements
  ArcaOS 5.x (built and tried on ArcaOS in VirtualBox only), with the kLIBC runtime RPMs
  (libc, libgcc) that GCC 9 programs need.  Audio needs MMPM/2 and a working sound driver.
  Joysticks need the IBM game driver (GAMEDD.SYS 2.0 or newer).
  OpenGL needs OSMesa8.dll (Mesa for OS/2, not included) in a LIBPATH directory or beside the
  program.  Programs that do not use OpenGL do not need it.

Contents
  bin\sdl3.dll          put it in a LIBPATH directory, or beside the program
  lib\sdl3.a            import library for GCC
  lib\sdl3.lib          import library (OMF)
  lib\pkgconfig\sdl3.pc for pkg-config; adjust "prefix" if you do not install to /usr/local
  include\SDL3\         headers
  samples\              a small program that opens a window and plays a tone
  src\os2-sdl3.patch    all OS/2 changes, against the pristine SDL release-3.4.22 sources
  LICENSE.txt           zlib license

Building a program (GCC)
  gcc -mstackrealign -Zomf -Zhigh-mem -I<dir>\include -o hello.exe hello.c <dir>\lib\sdl3.a

  -mstackrealign: OS/2 only keeps the stack 4 bytes aligned, GCC expects 16 for SSE code.
  SDL3 itself is built this way; use it for your own code too.

  The import libraries use GCC's names (leading underscore).  Other compilers have not been tried.

Drivers
  video     os2    Presentation Manager window drawn through DIVE; software renderer
  audio     dart   MMPM/2 Direct Audio RouTines, playback and recording
  joystick         GAME$ game port, including the virtual port of GAMEPAD.SYS
  OpenGL           through OSMesa8.dll; SDL's "opengl" renderer only when it is asked for

Environment variables
  SDL_AUDIO_SHARE=1      open the sound device shareable (the default is exclusive)
  SDL_AUDIO_LINEIN=1     record from line-in instead of the microphone
  SDL_AUDIO_RECVOL=n     recording level 0..100 (default 90)
  SDL_OS2_JOYSTICK="name axes buttons"
                         describe one custom joystick instead of the automatic setup

  Audio needs the MMBASE variable that CONFIG.SYS normally sets.  Where it is missing (some
  remote or service sessions) audio is reported unavailable.

Status
  Tried on ArcaOS in a virtual machine:
    windows, software renderer, keyboard and text input, message box, window title and size,
    DART playback and recording (data rates only: the sound was not listened to),
    joystick axes and buttons fed through GAMEPAD$, entering and leaving fullscreen,
    OpenGL with Mesa's software renderer.
  Not tried:
    real mouse movement and buttons, relative mouse mode deltas, mouse grab,
    maximize/minimize, real hardware, a real game port, USB pads through a driver stack.
  Not ported yet:
    GRADD/VMAN video output, window shapes, drag and drop, haptics, sensors, HIDAPI,
    camera, native file dialogs, tray, processes.

Known limits
  With a virtual game port the system cannot tell whether a pad is plugged in, so SDL may list
  joysticks A and B although nothing is connected.

Changes
  alpha 7: SDL_RestoreWindow() brings the window to the front; audio start no longer
           changes the FPU settings of the program; timer rounds that DosTmrQueryTime()
           loses on some machines are added back (tried with simulated losses only).
  alpha 6: OpenGL through OSMesa8.dll (Mesa for OS/2), contributed through the OS2World
           forum.  Tried with Mesa 24.3.4 softpipe; direct GPU presentation not tried.
  alpha 5: with GAMEPAD.SYS loaded and no pad connected, the joysticks no longer read
           as held up and left with every button down.
  alpha 4: fixed black windows when a window is created hidden and then shown (as
           SDL_CreateWindowAndRenderer does); starting video no longer leaves FPU
           exceptions unmasked (0.0/0.0 ended in SIGFPE).
  alpha 3: leaving fullscreen restores the window size, picture and position; a fullscreen
           window no longer moves; window positions are no longer rounded to 8 pixels.
  alpha 2: fixed a crash (stack alignment) when audio had to be resampled on SDL's own thread.

Credits
  SDL is by Sam Lantinga and contributors.  The OS/2 drivers are derived from the SDL2 OS/2
  port (video and audio by Andrey Vasilkin, joystick by Daniel Caetano).
  OpenGL support by Jens (OS2World forum).
