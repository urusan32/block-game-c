# make        build the game (./block-game)
# make run    build and play
# make test   run the Gherkin scenarios (needs behave)

CFLAGS ?= -O2 -g
WARN   := -std=c11 -Wall -Wextra -Wshadow -MMD -MP
SDL_CFLAGS = $(shell pkg-config --cflags sdl2)
SDL_LIBS   = $(shell pkg-config --libs sdl2)
BEHAVE ?= behave

CORE := build/game.o build/app.o build/scores.o
GUI  := build/main.o build/render.o build/audio.o

all: block-game

block-game: $(CORE) $(GUI)
	$(CC) $(CFLAGS) $^ -o $@ $(SDL_LIBS) -lm

# The driver has no SDL dependency: it runs the game rules on simulated time.
build/driver: $(CORE) build/driver.o
	$(CC) $(CFLAGS) $^ -o $@

$(GUI): WARN += $(SDL_CFLAGS)

build/%.o: src/%.c | build
	$(CC) $(WARN) $(CFLAGS) -c $< -o $@

build/%.o: tests/%.c | build
	$(CC) $(WARN) $(CFLAGS) -Isrc -c $< -o $@

build:
	mkdir -p $@

run: block-game
	./block-game

test: build/driver
	$(BEHAVE) --format progress features

clean:
	rm -rf build block-game

.PHONY: all run test clean
-include $(wildcard build/*.d)
