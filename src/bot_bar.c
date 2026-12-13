#include "bot_bar.h"

int _destroy_bar (bar* b) {
  free(b);
  return SUCCESS;
}

int _init_bar (bar* b, file* f, text_slice* txt_slc_) {
  if (!b || !f || !f->filename) return ERROR;

  b->splash_size = strlen(VER_SPLASH);
  b->filename_size = strlen(f->filename);

  b->bar_f = f;
  b->txt_slc = txt_slc_;

  return SUCCESS;
}

int _display_splash(bar *b) {
  if (!b) return ERROR;
  int size_y, size_x;
  getmaxyx(stdscr, size_y, size_x);
  if (size_y <= 0 || size_x <= 0) return ERROR;

  attron(A_REVERSE);

  // Version splash
  mvprintw(size_y - 1, 0, "%.*s", size_x, VER_SPLASH);
  attroff(A_REVERSE);

  return SUCCESS;
}

int _display_lines_count(bar *b) {
  if (!b || !b->bar_f || !b->bar_f->txt_head || !b->txt_slc) return ERROR;

  int size_x, size_y;
  int cursor_x, cursor_y;

  getmaxyx(stdscr, size_y, size_x);
  getyx(stdscr, cursor_y, cursor_x);
  if (size_y <= 0 || size_x <= 0) return ERROR;

  char lines_count[256];
  const char* fname = b->bar_f->filename ? b->bar_f->filename : "";

  snprintf(lines_count, sizeof(lines_count), "%s | %zu/%zu",
           fname,
           b->txt_slc->current_line_num + 1,
           b->bar_f->txt_head->num_of_lines);

  b->lines_count_size = strlen(lines_count);

  attron(A_REVERSE);

  // Clear everything after the version splash so shrinking counts leave no artifacts
  int clear_start = (int)b->splash_size;
  if (clear_start < size_x) {
    for (int col = clear_start; col < size_x; col++) {
      mvaddch(size_y - 1, col, ' ');
    }
  }

  if ((int)b->lines_count_size + 1 < size_x) {
    int start_x = size_x - (int)b->lines_count_size - 1;
    mvprintw(size_y - 1, start_x, "%s", lines_count);
  } else {
    mvprintw(size_y - 1, 0, "%.*s", size_x, lines_count);
  }

  attroff(A_REVERSE);

  move(cursor_y, cursor_x);
  return SUCCESS;
}

int _display_bar(bar* b) {
  if (!b) return ERROR;

  // Fill bar background with blank spaces
  int size_x, size_y;
  getmaxyx(stdscr, size_y, size_x);
  if (size_y <= 0 || size_x <= 0) return ERROR;

  char* blank_line = calloc((size_t)size_x + 1, sizeof(char));
  if (!blank_line) return ERROR;

  memset(blank_line, ' ', (size_t)size_x);

  attron(A_REVERSE);
  mvaddstr(size_y - 1, 0, blank_line);
  attroff(A_REVERSE);

  free(blank_line);

  _display_splash(b);
  _display_lines_count(b);

  return SUCCESS;
}
