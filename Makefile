# K. N. King, C Programming: A Modern Approach (C99) -- simple Makefile for one-file programs in src/chXX/*.c
#
#   make run  FILE=src/ch01/hello.c   build + run one program
#   make build FILE=src/ch01/hello.c  just build it
#   make                              build every program in src/
#   make new CH=02 NAME=drill         create src/ch02/drill.c
#   make MODE=release run FILE=...    optimized build (no sanitizers)
#   make clean                        delete build/
#
# Every program gets dbg(...) for free: include/dbg.h is force-included.
# Debug builds come with AddressSanitizer, UBSan and bounds checks.

# ---- toolchain (LLVM) -------------------------------------------------------
LLVM_VERSION ?= 22
CC           := clang-$(LLVM_VERSION)
LLVM_ROOT    := $(abspath $(shell $(CC) -print-resource-dir)/../../..)

# ---- flags ------------------------------------------------------------------
MODE ?= debug
BUILD := build/$(MODE)

CFLAGS := -std=c99 -Iinclude \
          -Wall -Wextra -Wpedantic -Wshadow -Wimplicit-fallthrough \
          -Wconversion -Wno-sign-conversion -Wstrict-prototypes \
          -Wvla -Wformat=2 -Wnull-dereference
ifeq ($(MODE),release)
  CFLAGS  += -O2 -DNDEBUG -DDBG_DISABLE
  LDFLAGS :=
else
  CFLAGS  += -O0 -g3 -fno-omit-frame-pointer \
             -fsanitize=address,undefined -fsanitize=bounds
  LDFLAGS := -fsanitize=address,undefined
endif
LDFLAGS += -fuse-ld=lld -lm
FORCE_INCLUDE := -include include/dbg.h

# ---- programs: src/ch01/hello.c -> build/debug/src/ch01/hello ---------------
SOURCES  := $(shell find src -name '*.c' 2>/dev/null)
PROGRAMS := $(patsubst %.c,$(BUILD)/%,$(SOURCES))

$(BUILD)/%: %.c Makefile
	@mkdir -p $(@D)
	@echo "  CC $<"
	@$(CC) $(CFLAGS) $(FORCE_INCLUDE) -MMD -MP -MF $@.d $< $(LDFLAGS) -o $@

-include $(PROGRAMS:=.d)

# ---- commands ---------------------------------------------------------------
.PHONY: all build run new clean check-file
.DEFAULT_GOAL := all

all: compile_flags.txt $(PROGRAMS)

check-file:
	@test -n "$(FILE)" || { echo "usage: make run FILE=src/ch01/hello.c"; exit 1; }
	@test -f "$(FILE)" || { echo "no such file: $(FILE)"; exit 1; }

build: check-file compile_flags.txt
	@$(MAKE) -s --no-print-directory $(BUILD)/$(basename $(FILE))

# (Ubuntu only installs a versioned llvm-symbolizer-NN; ASan needs it for
#  file:line in its reports.)
run: build
	@ASAN_SYMBOLIZER_PATH=$(LLVM_ROOT)/bin/llvm-symbolizer \
	    ./$(BUILD)/$(basename $(FILE)) $(ARGS)

new:
	@test -n "$(CH)" -a -n "$(NAME)" || { echo "usage: make new CH=02 NAME=drill"; exit 1; }
	@mkdir -p src/ch$(CH)
	@test ! -e src/ch$(CH)/$(NAME).c || { echo "src/ch$(CH)/$(NAME).c already exists"; exit 1; }
	@printf '%s\n' '// chapter $(CH): $(NAME)' '#include <stdio.h>' '' \
	    'int main(void) {' '  printf("Hello from chapter $(CH)!\n");' '  return 0;' '}' \
	    > src/ch$(CH)/$(NAME).c
	@echo "created src/ch$(CH)/$(NAME).c"

clean:
	rm -rf build

# clangd reads compile_flags.txt, so the editor uses exactly these (debug) flags.
compile_flags.txt: Makefile
	@printf '%s\n' -xc $(CFLAGS) $(FORCE_INCLUDE) > $@
