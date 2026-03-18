CC = gcc
CFLAGS = -O -Wall -Wextra -Wpedantic -Werror -std=c99
debug: CFLAGS = -O0 -ggdb -Wall -Wextra -Wpedantic -std=c99

LDLIBS = -lncurses

OBJS = game.o tetris.o

.PHONY: clean

game: $(OBJS)
game.o: tetris.h
tetris.o: tetris.h
debug: clean game
	gdbserver :12345 ./game
clean:
	rm -f game $(OBJS)
