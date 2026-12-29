TARGET = AfterTheLastSignal
OBJS = src/main.o src/render.o src/textures.o src/world.o src/player.o src/save.o src/ui.o

INCDIR = src
CFLAGS = -O2 -G0 -Wall -Wextra -DPSP
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

LIBDIR =
LDFLAGS =
LIBS = -lpspgum -lpspgu -lpspctrl -lpspdisplay -lpsprtc -lpspkernel -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = AFTER THE LAST SIGNAL
PSP_FW_VERSION = 660
BUILD_PRX = 1

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
