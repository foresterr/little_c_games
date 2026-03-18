CC = gcc
CFLAGS = -O -Wall -Wextra -Wpedantic -Werror -std=c99
debug: CFLAGS = -O0 -ggdb -Wall -Wextra -Wpedantic -std=c99

LDLIBS = -lncurses

OBJS = life.o lifemodel.o

.PHONY: clean

life: lifemodel.o
life.o: lifemodel.h
lifemodel.o: lifemodel.h
debug: clean life
clean:
	rm life $(OBJS)
