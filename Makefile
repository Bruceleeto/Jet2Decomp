# JSRF for 32-bit x86 Linux, with GCC.
#
#   make -j8          compile everything
#   make -k -j8       compile everything, going on past errors (a .log beside each object)
#   make -k -j8 check   errors only, without generating code
#   make report       the errors of the last run, counted by message
#   make clean

CROSS ?=
CC    := $(CROSS)gcc
CXX   := $(CROSS)g++
BUILD ?= build
OPT   ?= -O1

# fold* and unwind_* only reproduce the original link (docs/layout.md); aliases and assembly are not GCC's.
sources = $(shell find $(1) -type f \( -name '*.c' -o -name '*.cpp' \) ! -name 'fold*' ! -name 'unwind_*' | sort)
GAME    := $(call sources,src/JSRF)
MUSASHI := $(call sources,src/MUSASHI)
CRI     := $(call sources,src/CRI)

obj      = $(patsubst %,$(BUILD)/%.o,$(1))
GAME_O    := $(call obj,$(GAME))
MUSASHI_O := $(call obj,$(MUSASHI))
CRI_O     := $(call obj,$(CRI))
OBJS      := $(GAME_O) $(MUSASHI_O) $(CRI_O)

# The code was written for VC7: integers wrap, memory is read through other types, null is tested after use, and
# wchar_t has 16 bits.
FLAGS := -m32 -march=pentium3 -mfpmath=sse $(OPT) -g -pipe -MMD -MP \
         -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -ffp-contract=off \
         -fms-extensions -mms-bitfields -malign-double -fshort-wchar -fno-pic -fno-stack-protector \
         -w -fmax-errors=40 \
         -include platform/include/msvc.h -Iplatform/include
CFLAGS   := $(FLAGS) -std=gnu99 -fpermissive
CXXFLAGS := $(FLAGS) -std=gnu++98 -fpermissive

# Files are read straight into structures, whose packing was /Zp4 in the game and /Zp8 elsewhere.
$(GAME_O): PACK := -fpack-struct=4

.PHONY: all check report clean
all: $(OBJS)

$(BUILD)/%.c.o: %.c
	@mkdir -p $(@D)
	@echo CC $<
	@$(CC) $(CFLAGS) $(PACK) -c $< -o $@ 2>$@.log || { cat $@.log; exit 1; }

$(BUILD)/%.cpp.o: %.cpp
	@mkdir -p $(@D)
	@echo CXX $<
	@$(CXX) $(CXXFLAGS) $(PACK) -c $< -o $@ 2>$@.log || { cat $@.log; exit 1; }

$(OBJS): Makefile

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

-include $(OBJS:.o=.d) $(CHECKS:=.d)
