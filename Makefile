TARGET = FemmeSouleBar
OBJS = main.o

CFLAGS = -O2 -G0 -Wall -I$(shell psp-config --pspsdk-path)/../psp/include/SDL
LIBS = -lSDL_image -lpng -ljpeg -lz -lSDL -lpspgu -lpspaudio -lpsphprm -lpspirkeyb -lpsppower -lm
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Femme Soule Bar

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
