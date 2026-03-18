#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ncurses.h>
#include "tetris.h"

#define SCALE_Y 2
#define SCALE_X 4
#define BOARD_WIN_H (BOARD_H * SCALE_Y + 2)
#define BOARD_WIN_W (BOARD_W * SCALE_X + 2)
#define INITIAL_TIMESTEP 1000
/* don't mess with ncurses default colors */
#define COLOR_OFFSET 8
#define BG_EMPTY (COLOR_OFFSET + 7)
#define BG_SPAWN (COLOR_OFFSET + 8)
#define BG_CLEAR (COLOR_OFFSET + 9)

static void init_display(void);
static void cleanup_display(void);
static void redraw_board(void);
static void put_board_pixel(WINDOW *win, int y, int x, int color);
static void row_remove_anim(short removed_count, short removed_lines[4]);
static void game_over_seq(char *message, bool clear_old_state);
static void popup(char *message);
static void redraw_score(void);
static void redraw_controls(void);
static void redraw_next(void);

WINDOW *gameboard_win, *popup_win, *score_win, *controls_win, *next_win;
int timestep;

int main(void)
{
  chtype ch;
  bool do_redraw = false;

  bool quick_drop = false;
  clock_t step_start;

  init_display();
  atexit(cleanup_display);
  init_game();
  redraw_controls();
  game_over_seq("Press any key to start", true);
  for (;;) {
    ch = getch();
    if (ch == 'q') {
      exit(EXIT_SUCCESS);
    }
    nodelay(stdscr, true);
    step_start = clock();
    for (;;) {
      if (piece_id == EMPTY) {
        if (!spawn_next_piece()) {
          redraw_board();
          game_over_seq("GAME  OVER", false);
          break;
        }
        pick_next_piece();
        redraw_next();
        redraw_score();
        do_redraw = true;
      }
      ch = getch();
      switch (ch) {
        case 'q':
          exit(EXIT_SUCCESS);
          break;
        case 'r':
          game_over_seq("Press any key to start", true);
          goto exit_inner_loop;
          break;
        case ' ':
          quick_drop = !quick_drop;
          break;
        case KEY_LEFT:
          do_redraw = move_piece(-1, 0);
          break;
        case KEY_RIGHT:
          do_redraw = move_piece(1, 0);
          break;
        case KEY_DOWN:
          do_redraw = rotate_piece(LEFT);
          break;
        case KEY_UP:
          do_redraw = rotate_piece(RIGHT);
          break;
      }
      if (((clock() - step_start) / (CLOCKS_PER_SEC / 1000)) >= (quick_drop ? 25 : timestep)) {
        if (move_piece(0, 1)) {
          do_redraw = true;
          step_start = clock();
        }
        else {
          quick_drop = false;
          int low_row = add_piece_to_board();
          short removed_count, removed_lines[4];
          removed_count = clear_full_lines(low_row, piece_size, removed_lines);
          clear_piece();
          if (removed_count > 0) {
            do_redraw = true;
            row_remove_anim(removed_count, removed_lines);
            redraw_score();
            compact_board(low_row);
            timestep = timestep >= 100 ? 1000 - (line_count / 10 * 100) : 100;
          }
        }
      }
      if (do_redraw) {
        redraw_board();
      }
    }
    exit_inner_loop: ;
  }
}

static void init_display(void)
{
  initscr();
  start_color();
  noecho();
  raw();
  curs_set(0);
  keypad(stdscr, TRUE);

  short colordefs[][3] = {
    {0   , 0   , 1000}, /* 0: blue - square */
    {1000, 500 , 0   }, /* 1: orange - T */
    {0   , 1000, 0   }, /* 2: green - L */
    {1000, 0   , 1000}, /* 3: magenta - J */
    {1000, 1000, 0   }, /* 4: yellow - Z */
    {0   , 1000, 1000}, /* 5: cyan - S */
    {1000, 0   , 0   }, /* 6: red - line */
    {0   , 0   , 0   }, /* 7: black - background */
    {120 , 120 , 120 }, /* 8: dark gray - spawn area */
    {700 , 700 , 700 }, /* 9: gray - cleared line */
  };
  for (int i = 0; i < (int)(sizeof(colordefs) / sizeof(colordefs[0])); i++) {
    init_color(COLOR_OFFSET + i, colordefs[i][0], colordefs[i][1], colordefs[i][2]);
    init_pair(COLOR_OFFSET + i, COLOR_OFFSET + i, COLOR_OFFSET + i);
  }

  gameboard_win = newwin(
      BOARD_WIN_H,
      BOARD_WIN_W,
      (LINES - BOARD_WIN_H) / 2,
      (COLS - BOARD_WIN_W) / 2
  );

  popup_win = newwin(
    3,
    30,
    (LINES - 3) / 2,
    (COLS - 30) / 2
  );

  score_win = newwin(
    6,
    26,
    (LINES - BOARD_WIN_H) / 2 + 1,
    ((COLS - BOARD_WIN_W) / 2) + BOARD_WIN_W
  );

  controls_win = newwin(
    7,
    26,
    ((LINES - BOARD_WIN_H) / 2) + 1,
    ((COLS - BOARD_WIN_W) / 2) - 27
  );

  next_win = newwin(
    4 * SCALE_Y + 2,
    6 * SCALE_X + 2,
    ((LINES - BOARD_WIN_H) / 2) + 7,
    ((COLS - BOARD_WIN_W) / 2) + BOARD_WIN_W
  );
  refresh();
}

static void cleanup_display(void)
{
  endwin();
}

static void redraw_board(void)
{
  for (int y = 0; y < BOARD_H; y++) {
    for (int x = 0; x < BOARD_W; x++) {
      short color;
      if (board[y][x] == EMPTY) {
        color = y < 4 ? BG_SPAWN : BG_EMPTY;
      }
      else {
        color = board[y][x] + COLOR_OFFSET;
      }
      put_board_pixel(gameboard_win, y, x, color);
    }
  }
  for (int y = 0; y < piece_size; y++) {
    for (int x = 0; x < piece_size; x++) {
      if (*(piece_shape + y * piece_size + x) == 1) {
        put_board_pixel(gameboard_win, piece_y + y, piece_x + x, piece_id + COLOR_OFFSET);
      }
    }
  }
  wborder(gameboard_win, 0, 0, ' ', 0, ' ', ' ', 0, 0);
  wrefresh(gameboard_win);
}

static void put_board_pixel(WINDOW *win, int y, int x, int color)
{
  for (int i = 0; i < SCALE_Y; i++) {
    wmove(win, y * SCALE_Y + i + 1, x * SCALE_X + 1);
    for (int j = 0; j < SCALE_X; j++) {
      waddch(win, ' ' | COLOR_PAIR(color));
    }
  }
}

static void row_remove_anim(short removed_count, short removed_lines[4])
{
  for (int n = 0; n < 2; n++) {
    for (int x = 0; x < BOARD_W; x++) {
      for (int l = 0; l < removed_count; l++) {
        put_board_pixel(gameboard_win, removed_lines[l], x, (n == 0 ? BG_CLEAR : BG_EMPTY));
      }
      wrefresh(gameboard_win);
      napms(20);
    }
  }
}

static void game_over_seq(char *message, bool clear_old_state)
{
  nodelay(stdscr, false);
  timestep = INITIAL_TIMESTEP;
  reset_game();
  if (clear_old_state) {
    redraw_board();
    redraw_next();
    redraw_score();
  }
  popup(message);
}

static void popup(char *message)
{
  werase(popup_win);
  box(popup_win, 0, 0);
  mvwaddstr(popup_win, 1, (getmaxx(popup_win) - strlen(message)) / 2, message);
  wrefresh(popup_win);
}

static void redraw_score(void)
{
  werase(score_win);
  mvwprintw(score_win, 1, 0,
    "  Pieces: %d\n"
    "  Lines:  %d\n"
    "  Score:  %d\n"
    "  Speed:  %d",
    piece_count, line_count, score, line_count < 100 ? line_count / 10 + 1 : 10
  );
  box(score_win, 0, 0);
  mvwaddstr(score_win, 0, 3, "SCORES");
  wrefresh(score_win);
}

static void redraw_controls(void)
{
  werase(controls_win);
  mvwaddstr(controls_win, 1, 0,
    "  Left/Right: Move\n"
    "  Up/Down: Rotate\n"
    "  Space: Drop\n"
    "  q: Quit\n"
    "  r: Restart"
  );
  box(controls_win, 0, 0);
  mvwaddstr(controls_win, 0, 3, "CONTROLS");
  wrefresh(controls_win);
}

static void redraw_next(void)
{
  werase(next_win);
  box(next_win, 0, 0);
  mvwaddstr(next_win, 0, 3, "NEXT");
  for (int y = 0; y < next_piece_size; y++) {
    for (int x = 0; x < next_piece_size; x++) {
      if (*(next_piece_shape + y * next_piece_size + x) == 1) {
        put_board_pixel(next_win,
          (4 - next_piece_size) / 2 + y,
          (6 - next_piece_size) / 2 + x,
          next_piece_id + COLOR_OFFSET
        );
      }
    }
  }
  wrefresh(next_win);
}
