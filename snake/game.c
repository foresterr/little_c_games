#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <ncurses.h>
#include "queueADT.h"
#include "snake.h"

#define INITIAL_TIMESTEP 200
#define MINIMAL_TIMESTEP 50
#define SPEED_STEP 10
#define INITIAL_FRUIT_WAIT_TURNS 10
#define FRUIT_WAIT_TURNS 50
#define PLAYSPACE_WIN_H PLAYSPACE_H + 2
#define PLAYSPACE_WIN_W PLAYSPACE_W * 2 + 2
#define WINDOWS_HOR_POS (COLS - PLAYSPACE_W * 2 + 2) / 2

static void init_display(void);
static void cleanup_display(void);
static void redraw_playspace(void);
static void redraw_message(char *msg);
static void redraw_info(void);
static void death_animation(void);
static void set_direction_from_ch(chtype ch);
static void confirm_replay(void);

WINDOW *playspace, *message, *info;
int timestep = INITIAL_TIMESTEP, fruit_countdown = INITIAL_FRUIT_WAIT_TURNS, fruit_count = 0;
clock_t step_start;

int main(void)
{
  chtype ch;
  init_display();
  atexit(cleanup_display);
  init_playspace();
  setup_playspace();
  redraw_playspace();
  redraw_info();

  for (;;) {
    ch = getch();
    if (ch == KEY_RESIZE) continue;
    if (ch == 'q') {
      exit(EXIT_SUCCESS);
    }
    else {
      ungetch(ch);
    }
    nodelay(stdscr, true);
    for (;;) {
      step_start = clock();
      ch = getch();
      if (ch == 'q') {
        exit(EXIT_SUCCESS);
      }
      set_direction_from_ch(ch);
      enum what_hit coll_res = check_collision();
      switch (coll_res) {
        case WALL:
        case SNAKE:
          nodelay(stdscr, false);
          goto endloop;
        case FRUIT:
          ++fruit_count;
          if (timestep >= MINIMAL_TIMESTEP) {
            timestep -= SPEED_STEP;
          }
          break;
        case NOTHING:
          break;
      }
      advance();
      if (fruit_countdown-- == 0) {
        add_fruit();
        fruit_countdown = FRUIT_WAIT_TURNS;
      }
      redraw_playspace();
      redraw_info();
      int step_delay = (clock() - step_start) / (CLOCKS_PER_SEC / 1000);
      napms(timestep - step_delay);
    }
endloop:
    death_animation();
    confirm_replay();
    setup_playspace();
    timestep = INITIAL_TIMESTEP;
    fruit_countdown = INITIAL_FRUIT_WAIT_TURNS;
    fruit_count = 0;
    redraw_playspace();
    redraw_info();
  }
  return 0;
}

static void set_direction_from_ch(chtype ch)
{
  switch (ch) {
    case KEY_RIGHT:
      set_direction(RIGHT);
      break;
    case KEY_DOWN:
      set_direction(DOWN);
      break;
    case KEY_LEFT:
      set_direction(LEFT);
      break;
    case KEY_UP:
      set_direction(UP);
      break;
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

  init_pair(1, COLOR_GREEN, COLOR_GREEN);
  init_pair(2, COLOR_YELLOW, COLOR_YELLOW);
  init_pair(3, COLOR_RED, COLOR_RED);

  playspace = newwin(
      PLAYSPACE_WIN_H,
      PLAYSPACE_WIN_W,
      (LINES - PLAYSPACE_WIN_H) / 2,
      WINDOWS_HOR_POS
  );
  message = newwin(
      3,
      PLAYSPACE_WIN_W,
      (LINES - PLAYSPACE_WIN_H) / 2 + PLAYSPACE_WIN_H,
      WINDOWS_HOR_POS
  );
  info = newwin(
      3,
      PLAYSPACE_WIN_W,
      (LINES - PLAYSPACE_WIN_H) / 2 - 3,
      WINDOWS_HOR_POS

  );
  refresh();
  redraw_message("Press Q to quit");
}

static void cleanup_display(void)
{
  endwin();
}

static void redraw_message(char *msg)
{
  werase(message);
  box(message, 0, 0);
  mvwaddstr(message, 1, (getmaxx(message) - strlen(msg)) / 2, msg);
  wrefresh(message);
}

static void redraw_playspace(void)
{
  Coord c;
  Queue q;
  werase(playspace);
  q = get_snake();
  for (c = queue_scan(q, NULL); c != NULL; c = queue_scan(NULL, NULL)) {
    mvwaddch(playspace, c->y + 1, c->x * 2 + 1, ' ' | COLOR_PAIR(1));
    waddch(playspace,  ' ' | COLOR_PAIR(1));
  }
  q = get_fruit();
  for (c = queue_scan(q, NULL); c != NULL; c = queue_scan(NULL, NULL)) {
    mvwaddch(playspace, c->y + 1, c->x * 2 + 1, ' ' | COLOR_PAIR(2));
    waddch(playspace,  ' ' | COLOR_PAIR(2));
  }
  box(playspace, 0, 0);
  wrefresh(playspace);
}

static void redraw_info(void)
{
  werase(info);
  mvwprintw(info, 1, 2, "Longnesssss of snek: %d", queue_len(get_snake()));
  mvwprintw(info, 1, getmaxx(info) / 2 - 10,"Fruitsss chomped: %d", fruit_count);
  mvwprintw(info, 1, getmaxx(info) - 16, "SSSpeed: %2d Hz", 1000 / timestep);
  box(info, 0, 0);
  wrefresh(info);
}

static void confirm_replay(void)
{
  chtype ch;
  redraw_message("Play again? (Y/N)");
  for (;;) {
    ch = getch();
    switch (ch) {
      case 'y':
        redraw_message("Press Q to quit");
        return;
      case 'n':
        exit(EXIT_SUCCESS);
    }
  }
}

static void death_animation(void)
{
  Queue q;
  Coord c;
  int i = 0;
  q = get_snake();
  Coord snake_coords[queue_len(q)];
  for (c = queue_scan(q, NULL); c != NULL; c = queue_scan(NULL, NULL)) {
    snake_coords[i++] = c;
  }
  for (i = queue_len(q) - 1; i >= 0; i--) {
    mvwaddch(playspace, snake_coords[i]->y + 1, snake_coords[i]->x * 2 + 1, ' ' | COLOR_PAIR(3));
    waddch(playspace,  ' ' | COLOR_PAIR(3));
    wrefresh(playspace);
    napms(100);
  }
  for (i = queue_len(q) - 1; i >= 0; i--) {
    mvwaddch(playspace, snake_coords[i]->y + 1, snake_coords[i]->x * 2 + 1, ' ');
    waddch(playspace,  ' ');
    wrefresh(playspace);
    napms(100);
  }
}
