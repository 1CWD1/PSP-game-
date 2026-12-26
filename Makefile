TARGET = FemmeSouleBar
OBJS = main.o img1.o img2.o img3.o

CFLAGS = -O2 -G0 -Wall -I$(shell psp-config --pspsdk-path)/../psp/include/SDL
LIBS = -lSDL_image -lpng -ljpeg -lz -lSDL -lpspgu -lpspaudio -lpsphprm -lpspirkeyb -lpsppower -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Femme Soule Bar

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

img1.o: bg1.png.JPG
	bin2o $< $@ img1

img2.o: bg2.png.JPG
	bin2o $< $@ img2

img3.o: bg3.png.JPG
	bin2o $< $@ img3
