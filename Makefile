# JSRF for 32-bit x86 Linux and the Dreamcast, with GCC.
#
#   make -j8          build build/jsrf
#   make -j8 objects  compile without linking
#   make -k -j8       compile everything, going on past errors (a .log beside each object)
#   make -k -j8 check   errors only, without generating code
#   make -j8 dreamcast   build jsrf.elf, with KallistiOS; its files are pc/ (platform/dreamcast/console.cpp says where it looks)
#   make disc         jsrf.cdi, with as much of pc/ as fits (mkdcdisc)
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
KOS_BASE ?= /opt/toolchains/dc/kos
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
PLATFORM   := $(wildcard platform/xbox/*.cpp platform/$(RENDERER)/*.cpp) $(if $(filter null,$(RENDERER)),,$(wildcard platform/draw/*.cpp)) platform/sound/$(SOUND).cpp $(if $(HEAP),platform/heap/heap.cpp platform/heap/kos.c)
ifdef DREAMCAST
PLATFORM   := $(filter-out platform/draw/input.cpp platform/pvr/window.cpp,$(PLATFORM)) $(wildcard platform/dreamcast/*.cpp)
endif
# The SH4's matrix instructions, and in C on Linux: git submodule update --init
ifeq ($(RENDERER),pvr)
$(if $(wildcard external/sh4zam/include),,$(error external/sh4zam is empty: git submodule update --init))
# without NDEBUG it checks the FPU's mode at every call
SH4ZAM_FLAGS := -DNDEBUG -isystem external/sh4zam/include
SH4ZAM     := $(if $(DREAMCAST),,external/sh4zam/source/sw/shz_xmtrx_sw.c)
endif
PLATFORM_O := $(call obj,$(PLATFORM) $(SH4ZAM))
MERGED_O   := $(call obj,platform/merged.cpp platform/cri_data.c)
TARGET     := $(BUILD)/jsrf$(if $(filter-out gl,$(RENDERER)),-$(RENDERER),$(if $(filter null,$(SOUND)),-silent))
LIBS       := $(if $(filter gl,$(RENDERER)),-lGL) $(if $(filter gl pvr sdl,$(RENDERER) $(SOUND)),-lSDL2) -lm -lpthread

ifeq ($(RENDERER)$(DREAMCAST),pvr)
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
CXXFLAGS = $(FLAGS) -std=gnu++98 -fpermissive $(FAST)

# Files are read straight into structures, whose packing was /Zp4 in the game and /Zp8 elsewhere.
$(GAME_O) $(BUILD)/platform/merged.cpp.o: PACK := -fpack-struct=4
# These include the system's headers, whose structures are not aligned the way Microsoft's are.
$(PLATFORM_O): PACK := $(if $(DREAMCAST),,-mno-align-double -mno-ms-bitfields) -std=gnu++17 $(if $(HEAP),-DHEAP) $(SH4ZAM_FLAGS) $(GPU_PVR_CFLAGS)
$(BUILD)/external/sh4zam/source/sw/shz_xmtrx_sw.c.o: PACK := -mno-align-double -mno-ms-bitfields -std=gnu17 -Iexternal/sh4zam/include
$(BUILD)/platform/heap/kos.c.o: PACK := -mno-align-double -mno-ms-bitfields -Iplatform/heap

# Every vertex and every sample goes through these on the CPU.
$(BUILD)/platform/draw/%.o $(BUILD)/platform/gl/%.o $(BUILD)/platform/pvr/%.o $(BUILD)/platform/sound/%.o: OPT := -O3 $(if $(DREAMCAST),,-msse2)
# On the SH4: multiply and add in one, 1/sqrt by its instruction, sqrtf without errno, and short copies not made into calls. (With -fno-finite-math-only every
# comparison would call __unordsf2.)
ifdef DREAMCAST
$(BUILD)/platform/draw/%.o $(BUILD)/platform/pvr/%.o: FAST := -ffast-math -ffp-contract=fast -fno-tree-loop-distribute-patterns
endif

.PHONY: all objects dreamcast disc check report clean viewer
all: $(TARGET)
objects: $(OBJS) $(PLATFORM_O) $(MERGED_O)

# KallistiOS's flags (its environ.sh), but not its optimisation
# -mno-ams: with that pass GCC 17 (20261118) reads the x of one vertex for another's, where two are multiplied into macl
KOS_MACHINE := -ml -m4-single -mfsrra -mfsca -mno-ams -ffunction-sections -fdata-sections -matomic-model=soft-gusa -ftls-model=local-exec \
               -D__DREAMCAST__ -D_arch_dreamcast=1 -D_arch_sub_pristine=1 -isystem $(KOS_BASE)/include \
               -isystem $(KOS_BASE)/kernel/arch/dreamcast/include -isystem $(KOS_BASE)/addons/include
dreamcast:
	@$(MAKE) --no-print-directory DREAMCAST=1 RENDERER=pvr SOUND=null CROSS=$(SH4) BUILD=build/dreamcast TARGET=jsrf.elf MACHINE='$(KOS_MACHINE)'

# All but the music, which is 1.5 GB of the 2.1. DISC_SETTINGS="JSRF_START=1,10,6 JSRF_TIMES=1" goes in the disc's jsrf.txt
DISC_SETTINGS ?=
disc: dreamcast
	@rm -rf build/disc && mkdir -p build/disc/Media
	@cp -al $(filter-out pc/Media/Z_ADX,$(wildcard pc/Media/*)) build/disc/Media/
	@printf '%s\n' $(DISC_SETTINGS) > build/disc/jsrf.txt
	@echo CDI jsrf.cdi
	@mkdcdisc -q -e jsrf.elf -D build/disc -o jsrf.cdi -n JSRF -N

ifdef DREAMCAST
# The compiler puts constructors where they run from the last to the first, so the objects are given the other way round.
# Its symbols begin with an underscore more.
reverse = $(if $(1),$(call reverse,$(wordlist 2,$(words $(1)),$(1))) $(firstword $(1)))
$(TARGET): $(OBJS) $(PLATFORM_O) $(MERGED_O) platform/merged.ld
	@echo LD $@
	@sed 's/\b_Z/__Z/g' platform/merged.ld > $(BUILD)/merged.ld
	@$(CXX) -ml -m4-single -g -o $@ -T$(KOS_BASE)/utils/ldscripts/shlelf.xc -nostdlib -Wl,--gc-sections -Wl,-Map,$(BUILD)/jsrf.map \
		$(PLATFORM_O) $(MERGED_O) $(call reverse,$(OBJS)) $(BUILD)/merged.ld -L$(KOS_BASE)/lib/dreamcast -L$(KOS_BASE)/addons/lib/dreamcast \
		-Wl,--start-group -lpthread -lkallisti -lstdc++ -lm -lc -lgcc -Wl,--end-group
	@$(CROSS)size $@
else
$(TARGET): $(OBJS) $(PLATFORM_O) $(MERGED_O) $(GPU_PVR_LIB) platform/merged.ld
	@echo LD $@
	@$(CXX) -m32 -no-pie -g -o $@ $(filter %.o %.ld %.a,$^) $(LIBS)
endif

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

# The stages in a browser: triangles, strips, seams, and what is seen from where. Reads game/
viewer:
	@python3 -B tools/viewer/server.py

clean:
	rm -rf $(BUILD)

-include $(OBJS:.o=.d) $(PLATFORM_O:.o=.d) $(MERGED_O:.o=.d) $(CHECKS:=.d)
