#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include "queueADT.h"
#include "snake.h"

static Queue snake, fruit;
static int food_level;
static enum direction cur_dir;
static Coord next_coord;

static Coord create_coord(int x, int y);
static bool coord_equal(const void *c1p, const void *c2p);
static Coord get_next_coord(void);
static Coord get_empty_coord(void);

void init_playspace(void)
{
  snake = queue_create(free);
  fruit = queue_create(free);
  srand((unsigned) time(NULL));
}

void setup_playspace(void)
{
  queue_flush(snake);
  queue_flush(fruit);
  cur_dir = UNSET;
  food_level = 5;
  queue_push(snake, create_coord(PLAYSPACE_W / 2, PLAYSPACE_H / 2));
}

void set_direction(enum direction dir)
{
  if (dir != (cur_dir + 2) % 4 || cur_dir == UNSET) { /* snake suicide prevention measures :) */
    cur_dir = dir;
  }
}

enum what_hit check_collision(void)
{
  Coord c;
  void *scanned;

  next_coord = get_next_coord();

  if (next_coord->x < 0 || next_coord->y < 0 ||
      next_coord->x >= PLAYSPACE_W || next_coord->y >= PLAYSPACE_H) {
    free(next_coord);
    return WALL;
  }
  for (c = queue_scan(snake, NULL); c != NULL; c = queue_scan(NULL, NULL)) {
    if (coord_equal(c, next_coord)) {
      free(next_coord);
      return SNAKE;
    }
  }
  for (c = queue_scan(fruit, &scanned); c != NULL; c = queue_scan(NULL, &scanned)) {
    if (coord_equal(c, next_coord)) {
      free(queue_remove(fruit, &scanned));
      ++food_level;
      return FRUIT;
    }
  }
  return NOTHING;
}

void advance(void)
{
  queue_push(snake, next_coord);
  if (food_level == 0) {
    free(queue_pop(snake));
  }
  else {
    --food_level;
  }
}

void add_fruit(void)
{
  Coord c = get_empty_coord();
  queue_push(fruit, c);
}

Queue get_snake(void)
{
  return snake;
}

Queue get_fruit(void)
{
  return fruit;
}

static Coord create_coord(int x, int y)
{
  Coord c = malloc(sizeof(Coord));
  if (c == NULL) {
    return NULL;
  }
  c->x = x;
  c->y = y;
  return c;
}

static bool coord_equal(const void *c1p, const void *c2p)
{
  const Coord c1 = (Coord) c1p;
  const Coord c2 = (Coord) c2p;
  return (c1->x == c2->x && c1->y == c2->y);
}

static Coord get_next_coord(void)
{
  int x, y;
  /* snake's head is queue's tail (last added node) */
  Coord c = queue_peektail(snake);
  switch (cur_dir) {
    case RIGHT:
      x = c->x + 1;
      y = c->y;
      break;
    case DOWN:
      x = c->x;
      y = c->y + 1;
      break;
    case LEFT:
      x = c->x - 1;
      y = c->y;
      break;
    case UP:
      x = c->x;
      y = c->y - 1;
      break;
    default:
      return NULL;
  }
  return create_coord(x, y);
}

/* get_empty_coord: returns a pointer to playspace coordinate which is not occupied by anything
 * at the moment.
 * using rand() is probably not very portable to a micro, in which case it should be replaced
 * by a custom function provided by whatever is using the snake "module"
 * also, this approach will slow down a lot when the board is almost full. Alternative would be to
 * get all empty coords in one pass (into an array or something), then pick from that, but that
 * would have somewhat high memory cost
 * */

static Coord get_empty_coord(void)
{
  Coord new, chk;
  bool new_is_unavl;
  do {
    new = create_coord(rand() % PLAYSPACE_W, rand() % PLAYSPACE_H);
    new_is_unavl = false;
    for (chk = queue_scan(snake, NULL); chk != NULL; chk = queue_scan(NULL, NULL)) {
      if (coord_equal(new, chk)) {
        new_is_unavl = true;
        free(new);
        break;
      }
    }
    if (new_is_unavl) continue;
    for (chk = queue_scan(fruit, NULL); chk != NULL; chk = queue_scan(NULL, NULL)) {
      if (coord_equal(new, chk)) {
        new_is_unavl = true;
        free(new);
        break;
      }
    }
  } while (new_is_unavl);
  return new;
}
