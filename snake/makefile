CC = gcc
CFLAGS = -O -Wall -Wextra -Wpedantic -Werror -std=c99
debug: CFLAGS = -O0 -ggdb -Wall -Wextra -Wpedantic -std=c99

LDLIBS = -lncurses

OBJS = game.o snake.o queueADT.o

.PHONY: clean

game: $(OBJS)
game.o: snake.h queueADT.h
snake.o: snake.h queueADT.h
queueADT.o: queueADT.h
debug: clean game
	gdbserver :12345 ./game
clean:
	rm -f game $(OBJS)
