CC ?= cc
PYTHON ?= python3
USE_SDL2 ?= 1
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
TARGET ?= christmas-anim-c

ifeq ($(USE_SDL2),1)
	SDL_CFLAGS := $(shell pkg-config --cflags sdl2)
	SDL_LIBS := $(shell pkg-config --libs sdl2)
	CFLAGS += -DUSE_SDL2=1 $(SDL_CFLAGS)
	LDFLAGS += $(SDL_LIBS)
else
	CFLAGS += -DUSE_SDL2=0
endif

ifeq ($(OS),Windows_NT)
	LDFLAGS += -lm -lwinmm
	BIN = $(TARGET).exe
else
	LDFLAGS += -lm
	BIN = $(TARGET)
endif

all: $(BIN)

$(BIN): christmas_anim.c
	$(CC) $(CFLAGS) christmas_anim.c -o $(BIN) $(LDFLAGS)

test-c: $(BIN)
	./$(BIN) --test

test-py:
	$(PYTHON) -m unittest discover -s tests -v

test: test-c test-py

run-c: $(BIN)
	./$(BIN)

run-c-gui: $(BIN)
	./$(BIN) --gui

run-py:
	$(PYTHON) christmas_anim.py

run-py-gui:
	$(PYTHON) christmas_anim.py --gui

clean:
	rm -rf $(TARGET) $(TARGET).exe *.wav build dist out pkgroot dmgroot *.spec

.PHONY: all test test-c test-py run-c run-c-gui run-py run-py-gui clean
