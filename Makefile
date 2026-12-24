include $(PSL1GHT)/ppu_rules

TITLE     := Col GPU Test
APPID     := COLY00002
CONTENTID := UP0001-$(APPID)_00-0000000000000000
BUILDDIR  := $(CURDIR)/build

T3DLIB := $(dir $(firstword $(shell find $(CURDIR)/tiny3D -name libtiny3d.a)))
CFLAGS := -O3 -ffast-math -Wall $(MACHDEP) -I$(PSL1GHT)/ppu/include -I$(CURDIR)/tiny3D/lib/include
LIBS   := -L$(T3DLIB) -L$(PSL1GHT)/ppu/lib -ltiny3d -lrsx -lgcm_sys -lio -lsysutil -lsysmodule -lrt -llv2 -lm

all: gpu.pkg

gpu.o: gpu.c game.h data.h tex_car.h garage.h driver.h hands.h skin.h mask.h cab.h props.h post.h
	$(CC) $(CFLAGS) -c gpu.c -o gpu.o

gpu.elf: gpu.o
	$(CC) $(MACHDEP) gpu.o $(LIBS) -o gpu.elf
	mkdir -p $(BUILDDIR)
