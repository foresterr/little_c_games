#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "tetris.h"

typedef struct piecedef {
  int8_t size;
  int8_t nrot;
  uint8_t **rots;
} Piecedef;

static const Piecedef pieces[] = {
  /* O tetromino */
  {
    .size = 2,
    .nrot = 1,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        1, 1,
        1, 1,
      }
    }
  },
  /* T tetromino */
  {
    .size = 3,
    .nrot = 4,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,0,1,
        0,1,1,
        0,0,1,
      },
      (uint8_t[]){
        0,0,0,
        0,1,0,
        1,1,1,
      },
      (uint8_t[]){
        1,0,0,
        1,1,0,
        1,0,0,
      },
      (uint8_t[]){
        0,0,0,
        1,1,1,
        0,1,0,
      },
    }
  },
  /* L tetromino */
  {
    .size = 3,
    .nrot = 4,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,1,1,
        0,0,1,
        0,0,1,
      },
      (uint8_t[]){
        0,0,0,
        0,0,1,
        1,1,1,
      },
      (uint8_t[]){
        1,0,0,
        1,0,0,
        1,1,0,
      },
      (uint8_t[]){
        0,0,0,
        1,1,1,
        1,0,0,
      },
    }
  },
  /* J tetromino */
  {
    .size = 3,
    .nrot = 4,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,0,1,
        0,0,1,
        0,1,1,
      },
      (uint8_t[]){
        0,0,0,
        1,0,0,
        1,1,1,
      },
      (uint8_t[]){
        1,1,0,
        1,0,0,
        1,0,0,
      },
      (uint8_t[]){
        0,0,0,
        1,1,1,
        0,0,1,
      },
    }
  },
  /* Z tetromino */
  {
    .size = 3,
    .nrot = 2,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,0,1,
        0,1,1,
        0,1,0,
      },
      (uint8_t[]){
        0,0,0,
        1,1,0,
        0,1,1,
      },
    }
  },
/* S tetromino */
  {
    .size = 3,
    .nrot = 2,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,1,0,
        0,1,1,
        0,0,1,
      },
      (uint8_t[]){
        0,0,0,
        0,1,1,
        1,1,0,
      },
    }
  },
  /* I tetromino */
  {
    .size = 4,
    .nrot = 4,
    .rots = (uint8_t *[]){
      (uint8_t[]){
        0,1,0,0,
        0,1,0,0,
        0,1,0,0,
        0,1,0,0,
      },
      (uint8_t[]){
        0,0,0,0,
        0,0,0,0,
        0,0,0,0,
        1,1,1,1,
      },
      (uint8_t[]){
        0,0,1,0,
        0,0,1,0,
        0,0,1,0,
        0,0,1,0,
      },
      (uint8_t[]){
        0,0,0,0,
        0,0,0,0,
        0,0,0,0,
        1,1,1,1,
      },
    }
  }
};

int8_t piece_id;
int8_t piece_size;
uint8_t *piece_shape;
int8_t piece_y, piece_x;
int8_t next_piece_id;
int8_t next_piece_size;
uint8_t *next_piece_shape;
int8_t board[BOARD_H][BOARD_W];
int8_t row_totals[BOARD_H];
int piece_count;
int line_count;
int score;

static int8_t piece_rot;
static int8_t next_piece_rot;

void init_game(void)
{
  srand((unsigned) time(NULL));
  clear_board();
}

void reset_game(void)
{
  piece_id = EMPTY;
  piece_size = 0;
  piece_count = 0;
  line_count = 0;
  score = 0;
  clear_board();
  pick_next_piece();
}

void clear_board(void)
{
  for (uint8_t y = 0; y < BOARD_H; y++) {
    for (uint8_t x = 0; x < BOARD_W; x++) {
      board[y][x] = EMPTY;
    }
    row_totals[y] = 0;
  }
}

void pick_next_piece(void) {
  next_piece_id = rand() % 7;
  next_piece_size = pieces[next_piece_id].size;
  next_piece_rot = rand() % pieces[next_piece_id].nrot;
  next_piece_shape = *(pieces[next_piece_id].rots + next_piece_rot);
}

bool spawn_next_piece(void)
{
  piece_id = next_piece_id;
  piece_size = next_piece_size;
  piece_rot = next_piece_rot;
  piece_shape = next_piece_shape;
  piece_x = (BOARD_W - piece_size) / 2;
  piece_y = 4 - piece_size; /* spawn pieces at consistent bottom height */
  if (collision_check(0, 0, piece_rot) == NONE) {
    piece_count++;
    return true;
  }
  else {
    return false;
  }
}

bool move_piece(int8_t x_offset, int8_t y_offset)
{
  if (collision_check(x_offset, y_offset, piece_rot) == NONE) {
    piece_x += x_offset;
    piece_y += y_offset;
    return true;
  }
  else {
    return false;
  }
}

bool rotate_piece(int8_t direction)
{
  int8_t new_rot = (piece_rot + direction + pieces[piece_id].nrot) % pieces[piece_id].nrot;
  int8_t x_offset = 0;
  int8_t cc;
  int8_t tries = pieces[piece_id].size / 2 + 1;
  while (tries > 0) {
    if ((cc = collision_check(x_offset, 0, new_rot)) == NONE) {
      piece_x += x_offset;
      piece_rot = new_rot;
      piece_shape = *(pieces[piece_id].rots + new_rot);
      return true;
    }
    else {
      x_offset -= cc;
      tries--;
    }
  }
  return false;
}

int8_t collision_check(int8_t x_offset, int8_t y_offset, int8_t rot)
{
  int8_t check_x;
  int8_t check_y;
  uint8_t *check_shape = *(pieces[piece_id].rots + rot);
  int8_t x_col;
  for (int8_t x = 0; x < piece_size; x++) {
    x_col = x % 2 == 0 ? x / 2 : (piece_size - 1 - x / 2);
    for (int8_t y = 0; y < piece_size; y++) {
      if (*(check_shape + y * piece_size + x_col) == 1) {
        check_x = piece_x + x_offset + x_col;
        check_y = piece_y + y_offset + y;
        if (board[check_y][check_x] != EMPTY
            || check_x < 0 || check_y < 0 || check_x >= BOARD_W || check_y >= BOARD_H) {
          return x % 2 == 0 ? LEFT : RIGHT;
        }
      }
    }
  }
  return NONE;
}

int8_t add_piece_to_board(void)
{
  int8_t low_row;
  for (int8_t x = 0; x < piece_size; x++) {
    for (int8_t y = 0; y < piece_size; y++) {
      if (*(piece_shape + y * piece_size + x) == 1) {
        board[piece_y + y][piece_x + x] = piece_id;
        ++row_totals[piece_y + y];
      }
    }
  }
  low_row = piece_y + piece_size - 1;
  return low_row;
}

int8_t clear_full_lines(int8_t lowest_line, int8_t n_lines, short removed_lines[4])
{
  int8_t removed_count = 0;
  for (int8_t y = lowest_line; y > lowest_line - n_lines; y--) {
    if (row_totals[y] == BOARD_W) {
      for (int x = 0; x < BOARD_W; x++) {
        board[y][x] = EMPTY;
      }
      row_totals[y] = 0;
      if (removed_lines != NULL) {
        removed_lines[removed_count] = y;
      }
      ++removed_count;
    }
  }
  line_count += removed_count;
  score += removed_count * removed_count;
  return removed_count;
}

void compact_board(int8_t lowest_line)
{
  int8_t swap_line;

  for (;;) {
    /* find lowest empty line */
    while (lowest_line >= 0 && row_totals[lowest_line] > 0) {
      --lowest_line;
    }
    swap_line = lowest_line - 1;
    /* find next non-empty line above */
    while (swap_line >= 0 && row_totals[swap_line] == 0) {
      --swap_line;
    }
    if (swap_line < 0) {
      break;
    }
    for (int8_t x = 0; x < BOARD_W; x++) {
      board[lowest_line][x] = board[swap_line][x];
      board[swap_line][x] = EMPTY;
    }
    row_totals[lowest_line] = row_totals[swap_line];
    row_totals[swap_line] = 0;
  }
}

void clear_piece(void) {
  piece_id = EMPTY;
  piece_size = 0;
}
