ifeq ($(strip $(PSL1GHT)),)
$(error PSL1GHT ayarli degil)
endif
include $(PSL1GHT)/ppu_rules

TITLE     := Col Yolu
APPID     := COLY00001
CONTENTID := UP0001-$(APPID)_00-0000000000000000
BUILDDIR  := $(CURDIR)/build

CFLAGS := -O3 -ffast-math -Wall $(MACHDEP) -I$(PSL1GHT)/ppu/include
LIBS   := -L$(PSL1GHT)/ppu/lib -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm

all: col.pkg

main.o: main.c game.h data.h tex_car.h
	$(CC) $(CFLAGS) -c main.c -o main.o

col.elf: main.o
	$(CC) $(MACHDEP) main.o $(LIBS) -o col.elf
	mkdir -p $(BUILDDIR)
