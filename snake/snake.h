#pragma once

#include "queueADT.h"

#define PLAYSPACE_H 32
#define PLAYSPACE_W 64

typedef struct coord {
  int y;
  int x;
} *Coord;

enum direction {RIGHT, DOWN, LEFT, UP, UNSET = -1};
enum what_hit {NOTHING, FRUIT, SNAKE, WALL};

/* init_playspace creates objects necessary for the game to function
 * note, handling random generator here is not very portable, probably passing functions to
 * initialize random generator (if needed) and get a random int could be an alternative
 * */
void init_playspace(void);

void setup_playspace(void);
enum what_hit check_collision(void);
void set_direction(enum direction dir);
void advance(void);
void add_fruit(void);
Queue get_snake(void);
Queue get_fruit(void);
