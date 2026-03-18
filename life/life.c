/* TODO:
 * - option to write and restore pattern (get bounds, write to text file, ask for file name in bottom bar,
 *   restore at cursor (top left), don't worry about flipping or rotating)
 */
#include <stdlib.h>
#include <time.h>
#include <ncurses.h>
#include <signal.h>
#include "lifemodel.h"

#define MAX_SPEED 15

enum interface_mode {INPUT, PLAYER};

WINDOW *topbar, *btbar, *view;
int offset_x, offset_y;

void on_resize(void);
void redraw_view(chtype *cell_repr);
void redraw_viewcell(int y, int x, enum state state, chtype *cell_repr);
void redraw_topbar(int mode, int speed, bool disp_halfgens);
void redraw_btbar(int mode);
void move_cursor(int y, int x);
void dump_pattern(char *filename);
void load_pattern(char *filename);

int main(void) {

  chtype ch;
  int pos_x, pos_y, bpos_x, bpos_y;
  int mode = INPUT;
  int speed = 0;
  static MEVENT mevent, amevent = {0};
  clock_t timer;
  bool lmouse_pressed = false, lmouse_clicked = false,
       rmouse_pressed = false, rmouse_clicked = false;
  bool disp_halfgens = true;
  char filename[33];

  initscr();
  start_color();
  noecho();
  raw();
  curs_set(0);
  mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);

  init_pair(1, COLOR_BLACK, COLOR_WHITE);
  init_pair(2, COLOR_GREEN, COLOR_BLACK);
  init_pair(3, COLOR_RED, COLOR_BLACK);

  chtype cell_repr[] = {' ', '@', 'O' | COLOR_PAIR(2), 'X' | COLOR_PAIR(3)};

  topbar = newwin(1, 0, 0, 0);
  btbar = newwin(1, 0, LINES - 1, 0);
  view = newwin(1, 1, LINES / 2, COLS / 2);
  wbkgd(topbar, COLOR_PAIR(1));
  wbkgd(btbar, COLOR_PAIR(1));
  keypad(stdscr, TRUE);

  clear_board();
  wmove(view, LINES / 2 - 1, COLS / 2);
  on_resize();
  redraw_topbar(mode, speed, disp_halfgens);
  redraw_btbar(mode);
  redraw_view(cell_repr);
  move_cursor(LINES / 2, COLS / 2);

  for (;;) {
    timer = clock();
    ch = getch();
    getyx(view, pos_y, pos_x);
    /* both modes keys */
    switch (ch) {
      case KEY_RESIZE:
        on_resize();
        redraw_topbar(mode, speed, disp_halfgens);
        redraw_btbar(mode);
        redraw_view(cell_repr);
        move_cursor(LINES / 2, COLS / 2);
        break;
      case 'q':
        endwin();
        return 0;
        break;
      case KEY_NPAGE:
        if (speed > 0) {
          if(--speed == 0 && mode == PLAYER) {
            nodelay(stdscr, FALSE);
          }
        }
        redraw_topbar(mode, speed, disp_halfgens);
        break;
      case KEY_PPAGE:
        if (speed < MAX_SPEED) {
          if (++speed == 1 && mode == PLAYER) {
            nodelay(stdscr, TRUE);
          }
        }
        redraw_topbar(mode, speed, disp_halfgens);
        break;
      case 'm':
        if (mode == INPUT) {
          mode = PLAYER;
          wchgat(view, 1, A_NORMAL, 0, NULL);
          wrefresh(view);
          if (speed > 0) {
            nodelay(stdscr, TRUE);
          }
        }
        else {
          mode = INPUT;
          if (halfgen) {
            finalize_generation();
            redraw_view(cell_repr);
          }
          nodelay(stdscr, FALSE);
          getmaxyx(view, pos_y, pos_x);
          move_cursor(pos_y / 2, pos_x / 2);
        }
        redraw_topbar(mode, speed, disp_halfgens);
        redraw_btbar(mode);
        break;
      case 'h':
        disp_halfgens = !disp_halfgens;
        redraw_topbar(mode, speed, disp_halfgens);
        break;
      case KEY_MOUSE:
        /* it's possible to get a release event *before* a press event in some cases */
        /* so, aggregate all mouse events in queue into single one before deciding */
        amevent = (MEVENT){0};
        while (getmouse(&mevent) != ERR) {
          if (mevent.bstate <= ALL_MOUSE_EVENTS) {
            amevent.bstate |= mevent.bstate;
          }
          amevent.x = mevent.x;
          amevent.y = mevent.y;
        }
        if (amevent.bstate & BUTTON4_PRESSED) {
          if (speed < MAX_SPEED) {
            if (++speed == 1 && mode == PLAYER) {
              nodelay(stdscr, TRUE);
            }
          }
          redraw_topbar(mode, speed, disp_halfgens);
          break;
        }
        if (amevent.bstate & BUTTON5_PRESSED) {
          if (speed > 0) {
            if(--speed == 0 && mode == PLAYER) {
              nodelay(stdscr, FALSE);
            }
          }
          redraw_topbar(mode, speed, disp_halfgens);
          break;
        }
        if (mode == PLAYER) {
          break;
        }
        pos_y = amevent.y; pos_x = amevent.x;
        if (!wenclose(view, pos_y, pos_x)) {
          break;
        }
        if ((amevent.bstate & BUTTON1_CLICKED) ||
            (amevent.bstate & BUTTON1_RELEASED && amevent.bstate & BUTTON1_PRESSED)) {
          lmouse_clicked = true;
          lmouse_pressed = false;
        }
        else if (amevent.bstate & BUTTON1_RELEASED) {
          lmouse_pressed = false;
        }
        else if (amevent.bstate & BUTTON1_PRESSED) {
          lmouse_pressed = true;
        }
        if ((amevent.bstate & BUTTON3_CLICKED) ||
            (amevent.bstate & BUTTON3_RELEASED && amevent.bstate & BUTTON3_PRESSED)) {
          rmouse_clicked = true;
          rmouse_pressed = false;
        }
        else if (amevent.bstate & BUTTON3_RELEASED) {
          rmouse_pressed = false;
        }
        else if (amevent.bstate & BUTTON3_PRESSED) {
          rmouse_pressed = true;
        }
        wmouse_trafo(view, &pos_y, &pos_x, FALSE);
        bpos_y = pos_y + offset_y;
        bpos_x = pos_x + offset_x;
        wchgat(view, 1, A_NORMAL, 0, NULL);
        if (lmouse_clicked) {
          flip_cell(bpos_y, bpos_x);
          redraw_viewcell(pos_y, pos_x, board[bpos_y][bpos_x].state, cell_repr);
          lmouse_clicked = false;
        } else if (rmouse_clicked) {
          set_cell(bpos_y, bpos_x, EMPTY);
          redraw_viewcell(pos_y, pos_x, board[bpos_y][bpos_x].state, cell_repr);
          rmouse_clicked = false;
        } else if (lmouse_pressed) {
          set_cell(bpos_y, bpos_x, ALIVE);
          redraw_viewcell(pos_y, pos_x, board[bpos_y][bpos_x].state, cell_repr);
        } else if (rmouse_pressed) {
          set_cell(bpos_y, bpos_x, EMPTY);
          redraw_viewcell(pos_y, pos_x, board[bpos_y][bpos_x].state, cell_repr);
        }
        move_cursor(pos_y, pos_x);

        break;
    }
    if (mode == INPUT) {
      switch (ch) {
        /* input mode keys */
        case KEY_RIGHT:
          move_cursor(pos_y, pos_x + 1);
          break;
        case KEY_LEFT:
          move_cursor(pos_y, pos_x - 1);
          break;
        case KEY_UP:
          move_cursor(pos_y - 1, pos_x);
          break;
        case KEY_DOWN:
          move_cursor(pos_y + 1, pos_x);
          break;
        case ' ':
          bpos_y = pos_y + offset_y;
          bpos_x = pos_x + offset_x;
          flip_cell(bpos_y, bpos_x);
          redraw_viewcell(pos_y, pos_x, board[bpos_y][bpos_x].state, cell_repr);
          move_cursor(pos_y, pos_x);
          break;
        case 'C':
          getyx(view, pos_y, pos_x);
          clear_board();
          redraw_view(cell_repr);
          redraw_topbar(mode, speed, disp_halfgens);
          move_cursor(pos_y, pos_x);
          break;
        case 'w':
          werase(btbar);
          waddstr(btbar, " File to save pattern to: ");
          curs_set(1);
          echo();
          wrefresh(btbar);
          wgetnstr(btbar, filename, 32);
          curs_set(0);
          noecho();
          dump_pattern(filename);
          redraw_btbar(mode);
          break;
        case 'r':
          werase(btbar);
          waddstr(btbar, " File to load pattern from: ");
          curs_set(1);
          echo();
          wrefresh(btbar);
          wgetnstr(btbar, filename, 32);
          curs_set(0);
          noecho();
          load_pattern(filename);
          redraw_view(cell_repr);
          redraw_btbar(mode);
          break;
      }
    }
    else {
      switch (ch) {
        /* player mode keys */
        case ' ':
        case ERR:
          if (halfgen) {
            finalize_generation();
          }
          else if (disp_halfgens) {
            start_generation();
          }
          else {
            start_generation();
            finalize_generation();
          }
          redraw_view(cell_repr);
          redraw_topbar(mode, speed, disp_halfgens);
          if (speed > 0) {
            napms(1000 / (speed * speed) - (clock() - timer) / (CLOCKS_PER_SEC / 1000));
          }
          break;
      }
    }
  }
}

void redraw_topbar(int mode, int speed, bool disp_halfgens) {
  char *mode_str[] = {"INPUT", "PLAYER"};
  werase(topbar);
  wprintw(topbar, "| Generation: %d%c ", generation, halfgen ? 'H' : ' ');
  wprintw(topbar, "| (M)ode: %s ", mode_str[mode]);
  wprintw(topbar, "| (H)alf-gens: %s ", disp_halfgens ? "SHOW" : "HIDE");
  wprintw(topbar, "| Speed: %d |", speed);
  wrefresh(topbar);
}

void redraw_btbar(int mode)
{
  const char *inpmode_str[] = {
    "Arrows: Move",
    "Space/LMB: Toggle",
    "RMB: Clear",
    "PgUp/PgDn: Speed",
    "Shift-C: Reset",
    "W: Save pattern",
    "R: Load pattern",
    "Q: Quit",
    NULL
  };
  const char *playmode_str[] = {
    "Space: Advance",
    "PgUp/PgDn: Speed",
    "Q: Quit",
    NULL
  };
  const char **p;
  if (mode == INPUT) {
    p = inpmode_str;
  }
  else {
    p = playmode_str;
  }
  werase(btbar);
  waddstr(btbar, "|");
  while (*p != NULL) {
    wprintw(btbar, " %s |", *p);
    p++;
  }
  wrefresh(btbar);
}

void redraw_view(chtype *cell_repr)
{
  int size_y, size_x;
  getmaxyx(view, size_y, size_x);
  for (int i = 0; i < size_y; i++) {
    for (int j = 0; j < size_x; j++) {
      mvwaddch(view, i, j, cell_repr[board[i + offset_y][j + offset_x].state]);
    }
  }
  wrefresh(view);
}

void redraw_viewcell(int y, int x, enum state state, chtype *cell_repr)
{
  mvwaddch(view, y, x, cell_repr[state]);
  wrefresh(view);
}

void on_resize(void)
{
  int view_y, view_x;
  mvwin(btbar, LINES - 1, 0);
  mvwin(view, BOARD_H > LINES ? 1 : (LINES - BOARD_H)/2, BOARD_W > COLS ? 0 : (COLS - BOARD_W)/2);
  wresize(view, BOARD_H < LINES - 2 ? BOARD_H : LINES - 2, BOARD_W < COLS ? BOARD_W : COLS);
  getmaxyx(view, view_y, view_x);
  offset_x = view_x < BOARD_W ? (BOARD_W - view_x) / 2 : 0;
  offset_y = view_y < BOARD_H ? (BOARD_H - view_y) / 2 : 0;
  refresh();
}

void move_cursor(int y, int x)
{
  int size_y, size_x;
  getmaxyx(view, size_y, size_x);
  if (y >= 0 && x >= 0 && y < size_y && x < size_x) {
    wchgat(view, 1, A_NORMAL, 0, NULL);
    mvwchgat(view, y, x, 1, A_REVERSE, 0, NULL);
    wrefresh(view);
  }
}

void dump_pattern(char *filename)
{
  FILE *fp = fopen(filename, "w");
  int y_start = BOARD_H, x_start = BOARD_W, y_end = 0, x_end = 0;
  if (fp == NULL) {
    werase(btbar);
    waddstr(btbar, " Cannot open file!");
    wrefresh(btbar);
    napms(500);
    return;
  }
  for (int i = 0; i < BOARD_H; i++) {
    for (int j = 0; j < BOARD_W; j++) {
      if (board[i][j].state == ALIVE) {
        if (y_start > i) {
          y_start = i;
        }
        if (x_start > j) {
          x_start = j;
        }
        if (y_end < i) {
          y_end = i;
        }
        if (x_end < j) {
          x_end = j;
        }
      }
    }
  }
  if (x_end < x_start || y_end < y_start) {
    fclose(fp);
    return;
  }
  for (int i = y_start; i <= y_end; i++) {
    for (int j = x_start; j <= x_end; j++) {
      putc(board[i][j].state == ALIVE ? '@' : '.', fp);
    }
    putc('\n', fp);
  }
  fclose(fp);
}

void load_pattern(char *filename)
{
  int y, start_x, x;
  char ch;
  FILE *fp = fopen(filename, "r");
  if (fp == NULL) {
    werase(btbar);
    waddstr(btbar, " Cannot open file!");
    wrefresh(btbar);
    napms(500);
    return;
  }
  getyx(view, y, start_x);
  x = start_x += offset_x;
  y += offset_y;
  while ((ch = getc(fp)) != EOF) {
    switch (ch) {
      case '.':
        set_cell(y, x++, EMPTY);
        break;
      case '@':
        set_cell(y, x++, ALIVE);
        break;
      case '\n':
        if ((ch = getc(fp)) == EOF) {
          break;
        } else {
          ungetc(ch, fp);
        }
        y++;
        x = start_x;
        break;
    }
  }
  fclose(fp);
  move_cursor(y - offset_y, x - offset_x);
}
