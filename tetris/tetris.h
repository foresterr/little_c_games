#include <stdint.h>
#include <stdbool.h>

#define BOARD_H 20
#define BOARD_W 10
#define EMPTY -1

enum direction {LEFT = -1, NONE = 0, RIGHT = 1};

extern int8_t board[BOARD_H][BOARD_W];
extern int8_t row_totals[BOARD_H];
extern int8_t next_piece_id;
extern int8_t next_piece_size;
extern uint8_t *next_piece_shape;
extern int8_t piece_id;
extern int8_t piece_size;
extern uint8_t *piece_shape;
extern int8_t piece_y; /* this is the upper left corner */
extern int8_t piece_x;
extern int piece_count;
extern int line_count;
extern int score;

/* Initialize game state (one time actions)
 * */
void init_game(void);

/* Resets game state (at start and after each game over)
 * */
void reset_game(void);

/* Clears the board by setting 0 in all cells
 * */
void clear_board(void);

/* Picks a random piece and its rotation state to be the next piece
 * Sets next_piece_id, next_piece_size and next_piece_shape
 * */
void pick_next_piece(void);

/* Spawns new piece determined by already selected next piece
 * Sets current piece positon in the center at the top of the board
 * Sets piece_id, piece_size, piece_shape, piece_x and piece_y
 * Returns true if piece was spawned with no obstruction, false if with obstruction (which means
 * game over)
 * */
bool spawn_next_piece(void);

/* Adds piece to board (by setting cells corresponding to current piece location to piece number
 * +1 because pieces are numbered from 0 and 0 on board means empty)
 * Sets tetr_id to -1 (a.k.a. no current piece) and tetr_size to 0
 * Returns position of the lowest board row modified
 * */
int8_t add_piece_to_board(void);

/* Moves piece to a new position
 * Returns true if move was successful, false if the move was obstructed
 * */
bool move_piece(int8_t x_offset, int8_t y_offset);

/* Rotates piece left or right
 * Returs true if rotation was successful, false if it was obstructed
 * Tries to shift piece left or right to be able to rotate, by at most piece size / 2 cells
 * (rounded down)
 * */
bool rotate_piece(int8_t direction);

/* Checks if piece will hit obstruction at a position relative to current position and at specific
 * rotation.
 * Returns value from enum direction: LEFT if piece would hit something with its left side,
 * RIGHT if with right side, NONE if there is no obstruction.
 * */
int8_t collision_check(int8_t x_offset, int8_t y_offset, int8_t rot);

/* Marks full lines on board as empty lines (changes row total only)
 * Returns number of lines cleared
 * Optionally stores cleared line numbers in removed_lines array
 * Starts from low_row, as rows below won't ever be impacted
 * Updates score tracking variables
 * */
int8_t clear_full_lines(int8_t lowest_line, int8_t n_lines, short removed_lines[4]);

/* Compacts board by removing empty lines sandwiched between non-empty lines
 * Starts from low_row and goes upwards
 * */
void compact_board(int8_t lowest_line);

/* Sets the current piece to NO_PIECE and current piece size to 0
 * */
void clear_piece(void);
