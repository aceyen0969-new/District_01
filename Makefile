TARGET = AOT-Homebrew
OBJS = main.o survivor.o

CFLAGS = -O2 -G0 -Wall
ASFLAGS = $(CFLAGS)

LIBS = -lpspgum -lpspgu -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = District 01

include $(PSPSDK)/lib/build.mak