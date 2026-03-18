#include "lifemodel.h"

struct cell board[BOARD_H][BOARD_W];
int generation = 0;
bool halfgen = false;

void clear_board(void)
{
  for (int i = 0; i < BOARD_H; i++) {
    for (int j = 0; j < BOARD_W; j++) {
      board[i][j].state = EMPTY;
      board[i][j].neighbors = 0;
    }
  }
  generation = 0;
  halfgen = false;
}

void set_cell(int y, int x, enum state state)
{
  if (board[y][x].state == state) {
    return;
  }
  board[y][x].state = state;
  for (int i = (y == 0 ? 0 : -1); i <= (y == BOARD_H - 1 ? 0 : 1); i++) {
    for (int j = (x == 0 ? 0 : -1); j <= (x == BOARD_W -1 ? 0 : 1); j++) {
      if (i == 0 && j == 0) {
        continue;
      }
      board[y + i][x + j].neighbors += (state == ALIVE ? 1 : -1);
    }
  }
}

void flip_cell(int y, int x)
{
  if (board[y][x].state == EMPTY) {
    set_cell(y, x, ALIVE);
  }
  else if (board[y][x].state == ALIVE) {
    set_cell(y, x, EMPTY);
  }
}

void start_generation(void)
{
  for (int i = 0; i < BOARD_H; i++) {
    for (int j = 0; j < BOARD_W; j++) {
      struct cell *cell = &board[i][j];
      if (cell->state == ALIVE && (cell->neighbors < 2 || cell->neighbors > 3)) {
        cell->state = DEAD;
      }
      else if (cell->state == EMPTY && (cell->neighbors == 3)) {
        cell->state = NEW;
      }
    }
  }
  halfgen = true;
}

void finalize_generation(void) {
  for (int i = 0; i < BOARD_H; i++) {
    for (int j = 0; j < BOARD_W; j++) {
      struct cell *cell = &board[i][j];
      if (cell->state == DEAD) {
        set_cell(i, j, EMPTY);
      }
      else if (cell->state == NEW) {
        set_cell(i, j, ALIVE);
      }
    }
  }
  halfgen = false;
  generation++;
}
