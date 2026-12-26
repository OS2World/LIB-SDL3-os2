CC = gcc
CFLAGS = -O2 -mstackrealign -std=gnu99 -Wall -Wno-pointer-sign -Wno-unused-local-typedefs -Wno-unused-function -I../sdl3/include -Inet/include -Inet/src -DHAVE_GETIFADDRS
OBJS = net/src/SDL_net.o

sdl3net.dll: $(OBJS) sdl3net.def
	$(CC) -Zdll -Zomf -Zhigh-mem -Zmap -o $@ $(OBJS) sdl3net.def ../package/out/sdl3.a -lcx

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
