#include <stdbool.h>
#include <stdint.h>

#define BOARD_H 200
#define BOARD_W 350

enum state {EMPTY, ALIVE, NEW, DEAD};

struct cell {
  uint8_t state;
  uint8_t neighbors;
};

extern int generation;
extern struct cell board[BOARD_H][BOARD_W];
extern bool halfgen;

void clear_board(void);
void start_generation(void);
void finalize_generation(void);
void set_cell(int y, int x, enum state state);
void flip_cell(int y, int x);
