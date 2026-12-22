# JSRF for 32-bit x86 Linux, with GCC.
#
#   make -j8          build build/jsrf
#   make -j8 objects  compile without linking
#   make -k -j8       compile everything, going on past errors (a .log beside each object)
#   make -k -j8 check   errors only, without generating code
#   make -j8 sh4      compile the game with the Dreamcast's compiler into build/sh4, without linking
#   make report       the errors of the last run, counted by message
#   make clean
# RENDERER=null builds build/jsrf-null, which draws nothing, plays nothing and opens no window
# SOUND=null builds build/jsrf-silent, which draws but plays nothing: the Dreamcast starts from this one too
# RENDERER=pvr builds build/jsrf-pvr, which draws through KallistiOS's PVR API on a software PVR (external/gpu_pvr) and
# reads only the files that tools/convert.py put in pc/
# HEAP=1 builds build/heap/jsrf-null or jsrf-pvr (by RENDERER), whose memory is an arena the size of the Dreamcast's
# (platform/heap/heap.cpp); tools/heap.py says what is in it

.DEFAULT_GOAL := all
CROSS ?=
CC    := $(CROSS)gcc
CXX   := $(CROSS)g++
BUILD ?= build$(if $(HEAP),/heap)
OPT   ?= -O1
MACHINE ?= -m32 -march=pentium3 -mfpmath=sse -mms-bitfields -malign-double
SH4   ?= /opt/toolchains/dc/sh-elf/bin/sh-elf-
RENDERER ?= gl
SOUND ?= $(if $(filter null,$(RENDERER)),null,sdl)

# fold* and unwind_* only reproduce the original link (docs/layout.md); aliases and assembly are not GCC's.
sources = $(shell find $(1) -type f \( -name '*.c' -o -name '*.cpp' \) ! -name 'fold*' ! -name 'unwind_*' | sort)
GAME    := $(call sources,src/JSRF)
MUSASHI := $(call sources,src/MUSASHI)
CRI     := $(call sources,src/CRI)

obj      = $(patsubst %,$(BUILD)/%.o,$(1))
GAME_O    := $(call obj,$(GAME))
MUSASHI_O := $(call obj,$(MUSASHI))
CRI_O     := $(call obj,$(CRI))
# Global constructors run in the order the objects are linked in: the original's (each file by the middle address of its
# functions). Files with only data are not in the list, and have no constructors.
ORDER     := $(shell cat platform/link_order.txt)
SOURCES   := $(GAME) $(MUSASHI) $(CRI)
OBJS      := $(call obj,$(filter $(SOURCES),$(ORDER)) $(filter-out $(ORDER),$(SOURCES)))

# What stands in for the Xbox: src/XDK is never built. merged.cpp and cri_data.c are the game's own, in GCC's terms.
PLATFORM   := $(wildcard platform/linux/*.cpp platform/$(RENDERER)/*.cpp) $(if $(filter null,$(RENDERER)),,$(wildcard platform/draw/*.cpp)) platform/sound/$(SOUND).cpp $(if $(HEAP),platform/heap/heap.cpp platform/heap/kos.c)
PLATFORM_O := $(call obj,$(PLATFORM))
MERGED_O   := $(call obj,platform/merged.cpp platform/cri_data.c)
TARGET     := $(BUILD)/jsrf$(if $(filter-out gl,$(RENDERER)),-$(RENDERER),$(if $(filter null,$(SOUND)),-silent))
LIBS       := $(if $(filter gl,$(RENDERER)),-lGL) $(if $(filter gl pvr sdl,$(RENDERER) $(SOUND)),-lSDL2) -lm -lpthread

ifeq ($(RENDERER),pvr)
GPU_PVR_DIR := external/gpu_pvr
GPU_PVR_OUT := $(BUILD)/external/gpu_pvr
ARCH_FLAGS  := -m32
SDL_CFLAGS  := -I/usr/include/SDL2
Q           := @
include external/gpu_pvr/gpu_pvr.mk
endif

# The code was written for VC7: integers wrap, memory is read through other types, null is tested after use, and
# wchar_t has 16 bits.
FLAGS := $(MACHINE) $(OPT) -g -pipe -MMD -MP \
         -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -ffp-contract=off \
         -fms-extensions -fshort-wchar -fno-pic -fno-stack-protector \
         -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -w -fmax-errors=40 \
         -include platform/include/msvc.h -Iplatform/include
$(if $(HEAP),$(OBJS): FLAGS += -include platform/heap/heap.h)
CFLAGS   = $(FLAGS) -std=gnu99 -fpermissive
CXXFLAGS = $(FLAGS) -std=gnu++98 -fpermissive

# Files are read straight into structures, whose packing was /Zp4 in the game and /Zp8 elsewhere.
$(GAME_O) $(BUILD)/platform/merged.cpp.o: PACK := -fpack-struct=4
# These include the system's headers, whose structures are not aligned the way Microsoft's are.
$(PLATFORM_O): PACK := -mno-align-double -mno-ms-bitfields -std=gnu++17 $(if $(HEAP),-DHEAP) $(GPU_PVR_CFLAGS)
$(BUILD)/platform/heap/kos.c.o: PACK := -mno-align-double -mno-ms-bitfields -Iplatform/heap

# Every vertex and every sample goes through these on the CPU.
$(BUILD)/platform/draw/%.o $(BUILD)/platform/gl/%.o $(BUILD)/platform/pvr/%.o $(BUILD)/platform/sound/%.o: OPT := -O3 -msse2

.PHONY: all objects sh4 game_objects check report clean
all: $(TARGET)
objects: $(OBJS) $(PLATFORM_O) $(MERGED_O)
sh4:
	@$(MAKE) --no-print-directory game_objects CROSS=$(SH4) BUILD=build/sh4 MACHINE=
game_objects: $(OBJS)

$(TARGET): $(OBJS) $(PLATFORM_O) $(MERGED_O) $(GPU_PVR_LIB) platform/merged.ld
	@echo LD $@
	@$(CXX) -m32 -no-pie -g -o $@ $(filter %.o %.ld %.a,$^) $(LIBS)

$(BUILD)/%.c.o: %.c
	@mkdir -p $(@D)
	@echo CC $<
	@$(CC) $(CFLAGS) $(PACK) -c $< -o $@ 2>$@.log || { cat $@.log; exit 1; }

$(BUILD)/%.cpp.o: %.cpp
	@mkdir -p $(@D)
	@echo CXX $<
	@$(CXX) $(CXXFLAGS) $(PACK) -c $< -o $@ 2>$@.log || { cat $@.log; exit 1; }

$(OBJS) $(PLATFORM_O) $(MERGED_O): Makefile

CHECKS := $(OBJS:.o=.ok)
$(GAME_O:.o=.ok): PACK := -fpack-struct=4
check: $(CHECKS)
$(BUILD)/%.c.ok: %.c
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) $(PACK) -fsyntax-only -MF $@.d -MT $@ $< 2>$@.log && touch $@
$(BUILD)/%.cpp.ok: %.cpp
	@mkdir -p $(@D)
	@$(CXX) $(CXXFLAGS) $(PACK) -fsyntax-only -MF $@.d -MT $@ $< 2>$@.log && touch $@
$(CHECKS): Makefile

report:
	@echo "$$(find $(BUILD) -name '*.ok' | wc -l) of $(words $(OBJS)) pass check, $$(find $(BUILD) -name '*.o' | wc -l) compiled"
	@find $(BUILD) -name '*.log' | xargs cat | grep -E 'error:' | sed -E 's/^[^ ]+ //' | sort | uniq -c | sort -rn | head -60

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d) $(PLATFORM_O:.o=.d) $(MERGED_O:.o=.d) $(CHECKS:=.d)
