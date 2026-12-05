# Makefile for tiara (raylib game) — supports macOS and Linux.
#
# Usage:
#   make            build a release binary (./tiara)
#   make debug      build with debug symbols and no optimisation
#   make run        build and run (from the project dir, so assets/ resolves)
#   make clean      remove build artifacts
#
# Override variables on the command line, e.g.:
#   make CC=gcc
#   make RAYLIB_CFLAGS=-I/path/include RAYLIB_LIBS="-L/path/lib -lraylib"

TARGET   := tiara
SRC      := tiara.c

CC       ?= cc
CFLAGS   ?= -O2
CFLAGS   += -Wall -Wextra -std=c99
LDFLAGS  ?=
LDLIBS   ?=

UNAME_S  := $(shell uname -s)

# --- raylib flags -----------------------------------------------------------
# Prefer pkg-config; fall back to per-platform defaults.
HAVE_PKGCONFIG := $(shell pkg-config --exists raylib 2>/dev/null && echo yes)

ifeq ($(HAVE_PKGCONFIG),yes)
    RAYLIB_CFLAGS ?= $(shell pkg-config --cflags raylib)
    RAYLIB_LIBS   ?= $(shell pkg-config --libs raylib)
endif

ifeq ($(UNAME_S),Darwin)
    # Homebrew prefix (Apple Silicon: /opt/homebrew, Intel: /usr/local)
    BREW_PREFIX   := $(shell brew --prefix 2>/dev/null || echo /usr/local)
    RAYLIB_CFLAGS ?= -I$(BREW_PREFIX)/include
    RAYLIB_LIBS   ?= -L$(BREW_PREFIX)/lib -lraylib
    LDLIBS        += -framework OpenGL -framework Cocoa -framework IOKit \
                     -framework CoreVideo -framework CoreAudio
else ifeq ($(UNAME_S),Linux)
    RAYLIB_LIBS   ?= -lraylib
    # Needed when linking against a static libraylib.a; harmless otherwise.
    LDLIBS        += -lGL -lm -lpthread -ldl -lrt -lX11
else
    $(error Unsupported platform: $(UNAME_S). Only macOS and Linux are supported)
endif

CFLAGS += $(RAYLIB_CFLAGS)
LDLIBS := $(RAYLIB_LIBS) $(LDLIBS)

# --- targets ----------------------------------------------------------------
.PHONY: all debug run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDFLAGS) $(LDLIBS)

debug: CFLAGS := $(filter-out -O2,$(CFLAGS)) -O0 -g -DDEBUG
debug: clean $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf $(TARGET) $(TARGET).dSYM
