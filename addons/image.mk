CC = gcc
CFLAGS = -O2 -mstackrealign -std=gnu99 -Wall -Wno-pointer-sign -Wno-unused-local-typedefs -Wno-unused-function -I../sdl3/include -Iimage/include -Iimage/src -DUSE_STBIMAGE -DLOAD_ANI -DLOAD_BMP -DLOAD_GIF -DLOAD_JPG -DLOAD_LBM -DLOAD_PCX -DLOAD_PNG -DLOAD_PNM -DLOAD_QOI -DLOAD_SVG -DLOAD_TGA -DLOAD_XCF -DLOAD_XPM -DLOAD_XV -DSAVE_ANI=1 -DSAVE_BMP=1 -DSAVE_GIF=1 -DSAVE_JPG=1 -DSAVE_PNG=1 -DSAVE_TGA=1
OBJS = image/src/IMG.o \
  image/src/IMG_ani.o \
  image/src/IMG_anim_decoder.o \
  image/src/IMG_anim_encoder.o \
  image/src/IMG_avif.o \
  image/src/IMG_bmp.o \
  image/src/IMG_gif.o \
  image/src/IMG_gpu.o \
  image/src/IMG_jpg.o \
  image/src/IMG_jxl.o \
  image/src/IMG_lbm.o \
  image/src/IMG_libpng.o \
  image/src/IMG_pcx.o \
  image/src/IMG_png.o \
  image/src/IMG_pnm.o \
  image/src/IMG_qoi.o \
  image/src/IMG_stb.o \
  image/src/IMG_svg.o \
  image/src/IMG_tga.o \
  image/src/IMG_tif.o \
  image/src/IMG_webp.o \
  image/src/IMG_xcf.o \
  image/src/IMG_xpm.o \
  image/src/IMG_xv.o \
  image/src/IMG_xxx.o \
  image/src/xmlman.o

sdl3img.dll: $(OBJS) sdl3img.def
	$(CC) -Zdll -Zomf -Zhigh-mem -Zmap -o $@ $(OBJS) sdl3img.def ../package/out/sdl3.a 

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<
