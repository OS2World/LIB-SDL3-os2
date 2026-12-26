CC = gcc
CFLAGS = -O2 -mstackrealign -std=gnu99 -Wall -Wno-pointer-sign -Wno-unused-local-typedefs -Wno-unused-function -I../sdl3/include -Ittf/include -Ittf/src -IC:/usr/include/freetype2
OBJS = ttf/src/SDL_gpu_textengine.o \
  ttf/src/SDL_hashtable.o \
  ttf/src/SDL_hashtable_ttf.o \
  ttf/src/SDL_renderer_textengine.o \
  ttf/src/SDL_surface_textengine.o \
  ttf/src/SDL_ttf.o

sdl3ttf.dll: $(OBJS) sdl3ttf.def
	$(CC) -Zdll -Zomf -Zhigh-mem -Zmap -o $@ $(OBJS) sdl3ttf.def ../package/out/sdl3.a -lfreetype

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
