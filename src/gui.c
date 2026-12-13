#include "gui.h"
#include "bot_bar.h"
#include "syntax_engine.h"

static size_t line_max_cursor_x(const text* line) {
  if (!line || !line->content) return 0;
  size_t len = strlen(line->content);
  if (len == 0) return 0;
  if (line->content[len - 1] == '\n') return len - 1;
  return len;
}

// OP functions
void _op_up(int* x, int* y) {*x=*x; *y=*y-1;}
void _op_down(int* x, int* y) {*x=*x; *y=*y+1;}
void _op_right(int* x, int* y) {*x=*x+1; *y=*y;}
void _op_left(int* x, int* y) {*x=*x-1; *y=*y;}

op_func eval_arrow(int k) {
  switch (k) {
    case KEY_UP:
      return _op_up;
      break;
    case KEY_DOWN:
      return _op_down;
      break;
    case KEY_LEFT:
      return _op_left;
      break;
    case KEY_RIGHT:
      return _op_right;
      break;
    default:
      return NULL;
  }
}

bool _can_move_cursor (int k, text* txt) {
  if (!txt || !txt->content) return false;

  int cursor_x, next_x;
  int cursor_y, next_y;

  // Getting current cursor position
  getyx(stdscr, cursor_y, cursor_x); 
  next_x = cursor_x;
  next_y = cursor_y;

  // Evaluating operator function
  op_func op = eval_arrow(k);
  if (!op) return false;
  op(&next_x, &next_y);

  // Evaluating cursor movement

  // TODO Case when txt is larger than screen x size
  if (next_x < 0) return false;

  // Cursor go to next line case
  if (next_y > cursor_y) {
    // Current Line is the last line
    if (!txt->next_line)
      return false;
    // Next line is smaller than target x
    if ((size_t)next_x > line_max_cursor_x(txt->next_line))
      return false;
  
  // Cursor go to previous line
  } else if (next_y < cursor_y) {
    // Current line is the first line
    if (!txt->prev_line)
      return false;
    // Previous line is smaller than target x
    if ((size_t)next_x > line_max_cursor_x(txt->prev_line))
      return false;

  // Cursor stays at the same line
  } else {
    if ((size_t)next_x > line_max_cursor_x(txt))
      return false;
  }

  return true;
}

int _move_cursor (int k, text_head* head, text_slice* txt_slc, syntax_engine* sytx) {
  if (!head || !txt_slc || !txt_slc->current_line_ptr || !sytx) return ERROR;

  int cursor_x, new_x, size_x;
  int cursor_y, new_y, size_y;
  bool scroll = false;

  getyx(stdscr, cursor_y, cursor_x);
  getmaxyx(stdscr, size_y, size_x);
  (void)size_x;

  // Command options

  // End of line
  if (k == END_LINE) {
    move(cursor_y, (int)line_max_cursor_x(txt_slc->current_line_ptr));

    refresh();
    return SUCCESS;   
  } 

  // Begin of line
  if (k == BEGIN_LINE) {
    move(cursor_y , 0);

    refresh();
    return SUCCESS;      
  }

  // Go to end of next line 
  if (k == NEXT_LINE) {
    // Last linext
    if (!txt_slc->current_line_ptr->next_line) return ERROR;
    txt_slc->current_line_num += 1;

    // Scroll case
    if (cursor_y == size_y - 2) {
      text* new_first = _scroll_txt(1, txt_slc->first_scr_line);
      _display_txt(new_first, sytx);
      txt_slc->first_scr_line = new_first;

      move(cursor_y, (int)line_max_cursor_x(txt_slc->current_line_ptr->next_line));
      txt_slc->current_line_ptr = txt_slc->current_line_ptr->next_line;

      refresh();
      return SUCCESS;
    }

    // Regular case
    move(cursor_y + 1, (int)line_max_cursor_x(txt_slc->current_line_ptr->next_line));
    txt_slc->current_line_ptr = txt_slc->current_line_ptr->next_line;

    refresh();
    return SUCCESS;
  }

  // Go to end of prev line
  if (k == PREV_LINE) {
    // First line
    if (!txt_slc->current_line_ptr->prev_line) return ERROR;
    txt_slc->current_line_num -= 1;

    // Scroll case
    if (cursor_y == 0) {
      text* new_first = _scroll_txt(-1, txt_slc->first_scr_line);
      _display_txt(new_first, sytx);
      txt_slc->first_scr_line = new_first;

      move(cursor_y, (int)line_max_cursor_x(txt_slc->current_line_ptr->prev_line));
      txt_slc->current_line_ptr = (txt_slc->current_line_ptr->prev_line);

      refresh();
      return SUCCESS;
    }

    // Regular case
    move(cursor_y - 1, (int)line_max_cursor_x(txt_slc->current_line_ptr->prev_line));
    txt_slc->current_line_ptr = (txt_slc->current_line_ptr->prev_line);

    refresh();
    return SUCCESS;
  }

  // Go to begin of file
  if (k == BEGIN_FILE) {
    _display_txt(head->first_line, sytx);

    txt_slc->current_line_num = 0;
    txt_slc->current_line_ptr = head->first_line;
    txt_slc->first_scr_line = head->first_line;

    move(0, 0);
    refresh();
    return SUCCESS;
  }

  // Go to EOF
  if (k == END_FILE) {
    if (!head->last_line) return ERROR;
    txt_slc->current_line_ptr = head->last_line;
    txt_slc->current_line_num = head->num_of_lines > 0 ? head->num_of_lines - 1 : 0;

    // Calculating new first_scr_line
    size_t scroll_offset = (size_y > 2) ? (size_t)(size_y - 2) : 0;

    text* new_first = _scroll_txt(-(int)scroll_offset, head->last_line);
    txt_slc->first_scr_line = new_first;

    _display_txt(txt_slc->first_scr_line, sytx);

    int target_y = (head->num_of_lines > (size_t)(size_y - 1))
                     ? (size_y - 2)
                     : (int)(head->num_of_lines > 0 ? head->num_of_lines - 1 : 0);
    move(target_y, 0);
    refresh();
    return SUCCESS;     
  }

  // End of command options
  op_func op = eval_arrow(k);
  new_x = cursor_x;
  new_y = cursor_y;   

  if (op) {
    op(&new_x, &new_y);

    // Case when cursor mov causes an scroll in txt
    // TODO Refactorize scroll handling

    if (k == KEY_DOWN) {
      if (!txt_slc->current_line_ptr->next_line) return ERROR;
      txt_slc->current_line_ptr = txt_slc->current_line_ptr->next_line;
      txt_slc->current_line_num += 1;

      if (new_y == size_y - 1) {
        text* new_first = _scroll_txt(1, txt_slc->first_scr_line);
        _display_txt(new_first, sytx);
        txt_slc->first_scr_line = new_first;

        scroll = true;
      }
    } else if (k == KEY_UP) {
      if (!txt_slc->current_line_ptr->prev_line) return ERROR;
      txt_slc->current_line_ptr = txt_slc->current_line_ptr->prev_line;
      txt_slc->current_line_num -= 1;

      if (new_y == -1) {
        text* new_first = _scroll_txt(-1, txt_slc->first_scr_line);   
        _display_txt(new_first, sytx);
        txt_slc->first_scr_line = new_first;

        scroll = true;        
      }
    }

    if (!scroll) {
      move(new_y, new_x);
    } else {
      move(cursor_y, cursor_x);
    }

    refresh();

    return SUCCESS;   
  } else {
    return ERROR;
  }
}

int _write_at_cursor (int k,text_head* head, text_slice* txt_slc, syntax_engine* sytx) {
  if (!head || !txt_slc || !txt_slc->current_line_ptr || !sytx) return ERROR;

  int cursor_x, new_x;
  int cursor_y, new_y;
  int size_x, size_y;

  getyx(stdscr, cursor_y, cursor_x);
  getmaxyx(stdscr, size_y, size_x);
  (void)size_x;

  // Auxiliary vars
  size_t line_size = strlen(txt_slc->current_line_ptr->content);
  size_t max_x = line_max_cursor_x(txt_slc->current_line_ptr);

  text* aux_cell_ptr = NULL;
  text* aux_cell_ptr_ = NULL;

  // TODO Refactorize screen buffer handling

  switch (k) {
    // Case DELETE
    case KEY_DC:
      // Case when char removal causes line colapse
      if ((size_t)cursor_x >= max_x) {
        // Last line has no next line to collapse with
        if (!txt_slc->current_line_ptr->next_line) {
          new_x = cursor_x;
          new_y = cursor_y;
          break;
        }

        // Increase current line size
        size_t next_line_size = strlen(txt_slc->current_line_ptr->next_line->content);
        size_t prefix_len = (line_size > 0 && txt_slc->current_line_ptr->content[line_size - 1] == '\n')
                              ? line_size - 1
                              : line_size;
        char* resized = realloc(txt_slc->current_line_ptr->content, prefix_len + next_line_size + 1);
        if (!resized) return ERROR;
        txt_slc->current_line_ptr->content = resized;

        // Concatenate current line with next line
        strcpy(txt_slc->current_line_ptr->content + prefix_len,
               txt_slc->current_line_ptr->next_line->content);

        // Remove next line cell
        aux_cell_ptr = txt_slc->current_line_ptr->next_line;

        txt_slc->current_line_ptr->next_line = aux_cell_ptr->next_line;

        if (aux_cell_ptr->next_line) {
          aux_cell_ptr->next_line->prev_line = txt_slc->current_line_ptr;
        } else {
          head->last_line = txt_slc->current_line_ptr;
        }

        free(aux_cell_ptr->content);
        free(aux_cell_ptr);

        head->num_of_lines -= 1;

        //Writing on screen buffer
        if (_display_txt(txt_slc->first_scr_line, sytx) == ERROR) {
          return ERROR;
        }

      // Regular char deletion
      } else if ((size_t)cursor_x < line_size) {
        memmove(&(txt_slc->current_line_ptr->content[cursor_x]), 
                &(txt_slc->current_line_ptr->content[cursor_x + 1]),
                line_size - (size_t)cursor_x);

        txt_slc->current_line_ptr->content[line_size - 1] = '\0';

        // Write at screen buffer
        move(cursor_y, 0);
        clrtoeol();
        sytx->print_line_color(sytx, txt_slc->current_line_ptr->content, cursor_y, 0);
      }

      new_x = cursor_x;
      new_y = cursor_y;

      break;
    
    // Case BACKSPACE
    case 127:
    case KEY_BACKSPACE:
      if (txt_slc->current_line_num == 0 && cursor_x == 0) {
        new_x = cursor_x;
        new_y = cursor_y;
        break;
      } 

      // Case when char removal causes line colapse
      if (cursor_x == 0) {
        if (!txt_slc->current_line_ptr->prev_line) {
          new_x = cursor_x;
          new_y = cursor_y;
          break;
        }

        // Realloc previous line
        size_t prev_line_size = strlen(txt_slc->current_line_ptr->prev_line->content);
        size_t prev_prefix_len = (prev_line_size > 0 && txt_slc->current_line_ptr->prev_line->content[prev_line_size - 1] == '\n')
                                   ? prev_line_size - 1
                                   : prev_line_size;

        char* resized = realloc(
          txt_slc->current_line_ptr->prev_line->content,
          prev_prefix_len + line_size + 1);
        if (!resized) return ERROR;
        txt_slc->current_line_ptr->prev_line->content = resized;

        // Concatenate previous line with current line
        strcpy(txt_slc->current_line_ptr->prev_line->content + prev_prefix_len,
          txt_slc->current_line_ptr->content);

        // Remove current line cell
        aux_cell_ptr = txt_slc->current_line_ptr->next_line;
        aux_cell_ptr_ = txt_slc->current_line_ptr->prev_line;

        aux_cell_ptr_->next_line = aux_cell_ptr;

        // Corner case last line
        if (aux_cell_ptr) {
          aux_cell_ptr->prev_line = aux_cell_ptr_;
        } else {
          head->last_line = aux_cell_ptr_;
        }

        free(txt_slc->current_line_ptr->content);
        free(txt_slc->current_line_ptr);

        new_x = (int)prev_prefix_len;
        if (cursor_y == 0) {
          new_y = 0;
          txt_slc->first_scr_line = aux_cell_ptr_;
        } else {
          new_y = cursor_y - 1;
        }

        txt_slc->current_line_ptr = aux_cell_ptr_;
        txt_slc->current_line_num -= 1;
        head->num_of_lines -= 1;

        if (_display_txt(txt_slc->first_scr_line, sytx) == ERROR) return ERROR;

      // Regular Backspace deletion
      } else if ((size_t)cursor_x <= line_size) {
        memmove(&(txt_slc->current_line_ptr->content[cursor_x - 1]), 
          &(txt_slc->current_line_ptr->content[cursor_x]),
          line_size - (size_t)cursor_x + 1);

        txt_slc->current_line_ptr->content[line_size - 1] = '\0';

        move(cursor_y, 0);
        clrtoeol();
        sytx->print_line_color(sytx, txt_slc->current_line_ptr->content, cursor_y, 0);

        new_x = cursor_x - 1;
        new_y = cursor_y;     
      } else {
        new_x = cursor_x;
        new_y = cursor_y;
      }

      break;

    // Case TAB (ident line)
    case '\t':
    case KEY_STAB:
      // For now, 1 tab = 2 spaces
      if ((size_t)cursor_x > line_size) cursor_x = (int)line_size;

      // Increase size of line
      {
        char* resized = realloc(txt_slc->current_line_ptr->content, line_size + 3);
        if (!resized) return ERROR;
        txt_slc->current_line_ptr->content = resized;
      }

      // Shift elements
      memmove(&(txt_slc->current_line_ptr->content[cursor_x + 2]),
        &(txt_slc->current_line_ptr->content[cursor_x]),
        line_size - (size_t)cursor_x + 1);

      // Insert 2 spaces
      txt_slc->current_line_ptr->content[cursor_x] = ' ';
      txt_slc->current_line_ptr->content[cursor_x + 1] = ' ';

      new_x = cursor_x + 2;
      new_y = cursor_y;

      // Updating line screen buffer
      move(cursor_y, 0);
      clrtoeol();
      sytx->print_line_color(sytx, txt_slc->current_line_ptr->content, cursor_y, 0);

      break;

    // Case ENTER (new line)
    case '\n':
      if ((size_t)cursor_x > line_size) cursor_x = (int)line_size;

      // Allocate new line txt cell
      aux_cell_ptr = new_txt_cell(txt_slc->current_line_ptr->content + cursor_x);
      if (!aux_cell_ptr) return ERROR;

      // Change current line size
      {
        char* resized = realloc(txt_slc->current_line_ptr->content, (size_t)cursor_x + 2);
        if (!resized) {
          free(aux_cell_ptr->content);
          free(aux_cell_ptr);
          return ERROR;
        }
        txt_slc->current_line_ptr->content = resized;
      }
      txt_slc->current_line_ptr->content[cursor_x] = '\n';
      txt_slc->current_line_ptr->content[cursor_x + 1] = '\0';

      // Insert new line txt cell
      aux_cell_ptr_ = txt_slc->current_line_ptr->next_line;

      txt_slc->current_line_ptr->next_line = aux_cell_ptr;
      aux_cell_ptr->prev_line = txt_slc->current_line_ptr;

      aux_cell_ptr->next_line = aux_cell_ptr_;

      // Last line corner case
      if (aux_cell_ptr_) {
        aux_cell_ptr_->prev_line = aux_cell_ptr;
      } else {
        head->last_line = aux_cell_ptr;
      }

      // Increase num of lines
      head->num_of_lines += 1;

      // Move current line pointer
      txt_slc->current_line_ptr = txt_slc->current_line_ptr->next_line;
      txt_slc->current_line_num += 1;

      new_x = 0;
      if (cursor_y >= size_y - 2) {
        txt_slc->first_scr_line = _scroll_txt(1, txt_slc->first_scr_line);
        new_y = cursor_y;
      } else {
        new_y = cursor_y + 1;
      }

      //Writing on screen buffer
      if (_display_txt(txt_slc->first_scr_line, sytx) == ERROR) {
        return ERROR;
      }

      break;

    // Case common char (letter/num)
    default:
      if ((size_t)cursor_x > line_size) cursor_x = (int)line_size;

      // Increase size of line
      {
        char* resized = realloc(txt_slc->current_line_ptr->content, line_size + 2);
        if (!resized) return ERROR;
        txt_slc->current_line_ptr->content = resized;
      }

      // Shift elements
      memmove(&(txt_slc->current_line_ptr->content[cursor_x + 1]),
        &(txt_slc->current_line_ptr->content[cursor_x]),
        line_size - (size_t)cursor_x + 1);

      // Insert new char
      txt_slc->current_line_ptr->content[cursor_x] = (char) k;

      new_x = cursor_x + 1;
      new_y = cursor_y;

      // Updating line screen buffer
      move(cursor_y, 0);
      clrtoeol();
      sytx->print_line_color(sytx, txt_slc->current_line_ptr->content, cursor_y, 0);

  } //end switch key

  //Move cursor to correct place
  move(new_y, new_x);
  refresh();
  return SUCCESS;
}

int _display_txt (text* txt, syntax_engine* sytx) {
  // Failsafe
  if (!txt || !sytx) return ERROR;

  int size_x, size_y;
  getmaxyx(stdscr, size_y, size_x);
  (void)size_x;
  if (size_y < 2) return ERROR;

  text* txt_crawler;
  int scr_line = 0;
  int scr_limit = size_y - 2;

  for (txt_crawler = txt;
      txt_crawler && scr_line <= scr_limit;
      txt_crawler = txt_crawler->next_line) {

    move(scr_line, 0);
    clrtoeol();
    sytx->print_line_color(sytx, txt_crawler->content, scr_line, 0);
    scr_line += 1;
  }

  for (int i = scr_line; i <= scr_limit; i++) {
    move(i, 0);
    clrtoeol();
    mvprintw(i, 0, "*");
  }

  refresh();
  return SUCCESS;
}

int _run (file* f, syntax_engine* sytx) {
  if (!f->initialized) {
    return ERROR;
  }
  int size_x, size_y;
  bar b = bar_;

  // Init routines
  initscr();
  noecho();
  raw();
  start_color();
  setlocale(LC_CTYPE, "");
  //nonl();
  keypad(stdscr, TRUE);
  getmaxyx(stdscr, size_y, size_x);
  (void)size_x;
  sytx->init_color(sytx);
  bkgd(COLOR_PAIR(DEFAULT_COLOR));
  clear();

  if(_display_txt(f->txt_head->first_line, sytx) == ERROR) {
    return ERROR;
  }

  text_slice* txt_slc = calloc(1, sizeof(text_slice));
  txt_slc->current_line_ptr = f->txt_head->first_line;
  txt_slc->current_line_num = 0;
  txt_slc->first_scr_line = f->txt_head->first_line;

  // Initializing bar
  b.init(&b, f, txt_slc);
  b.display_bar(&b);

  move(0, 0);

  int k;
  text_head* cpy_buffer = NULL;
  bool buffer_exists = false;

  while (1) {
    k = getch();
    // TODO Refactorize GUI execution flow

    // Command cases
    if (k == CTRL('q')) {
      break;
    } else if (k ==  CTRL('v')) {
      _move_cursor(END_LINE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL('t')) {
      _move_cursor(BEGIN_LINE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL('c')) {
      _move_cursor(NEXT_LINE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL('x')) {
      _move_cursor(PREV_LINE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL(']')) {
      _move_cursor(BEGIN_FILE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL('\\')) {
      _move_cursor(END_FILE, f->txt_head, txt_slc, sytx);
    } else if (k == CTRL('u')) {
    // Clean old buffer if exists
    if (buffer_exists && cpy_buffer) _destroy_txt(cpy_buffer);

    cpy_buffer = _change_to_select_mode(txt_slc);
    buffer_exists = (cpy_buffer != NULL);

    } else if (k == CTRL('y')) {
    if (cpy_buffer && buffer_exists) {
      paste_from_txt(f->txt_head, txt_slc, cpy_buffer, sytx);

      free(cpy_buffer);
      cpy_buffer = NULL;
      buffer_exists = false;
    }
    // Insertion cases
    } else {
      if (is_arrow(k)) { 
        if (_can_move_cursor(k, txt_slc->current_line_ptr))
          _move_cursor(k, f->txt_head, txt_slc, sytx);
      } else { 
          _write_at_cursor(k, f->txt_head, txt_slc, sytx);
      }
    }

    usleep(250);
    b.display_lines_count(&b);
  }

  if (buffer_exists && cpy_buffer) _destroy_txt(cpy_buffer);
  free(txt_slc);

  attron(A_REVERSE);
  mvprintw(size_y-1, 0, "Salvar o buffer modificado? (s/N) => ");
  k = getch();

  if (k == 's' || k == 'S') {
    char filename[256];
    memset(filename, '\0', sizeof(filename));
    strncpy(filename, f->filename, sizeof(filename) - 1);

    echo();

    // TODO Implement bottom bar
    move(size_y-1, 0);
    clrtoeol();

    printw("Nome do arquivo => ");
    printw("%s", filename);

    k = getch();

    if (k != '\n' && k != ERR) {
      size_t cur_len = strlen(filename);
      if (cur_len + 1 < sizeof(filename)) {
        filename[cur_len] = (char)k;
        filename[cur_len + 1] = '\0';
        cur_len += 1;
      }
      if (cur_len + 1 < sizeof(filename)) {
        getnstr(filename + cur_len, (int)(sizeof(filename) - cur_len - 1));
      }
    }

    noecho();
    attroff(A_REVERSE);
    return _write_file(f, filename);
  }
  
  attroff(A_REVERSE);
  return SUCCESS;
}

text* _scroll_txt(int n_lines, text* txt) {
  if (!txt) return NULL;
  text* txt_crawler = txt;
  // Positive scroll case
  if (n_lines > 0) {
    int i = 0;
    while (txt_crawler->next_line && i < n_lines) {
      txt_crawler = txt_crawler->next_line;
      i += 1;
    }
  // Negative scroll case
  } else if (n_lines < 0) {
    int i = 0;
    int limit = -n_lines;
    while (txt_crawler->prev_line && i < limit) {
      txt_crawler = txt_crawler->prev_line;
      i += 1;
    }
  }
  return txt_crawler;
}

int _clean (void) {
  endwin();
  return SUCCESS;
}

text_head* _change_to_select_mode (text_slice* txt_slc) {

  // Create new txt_buffer
  text_head* txt_buffer = calloc(1, sizeof(text_head));

  if (!txt_buffer) return NULL;

  txt_buffer->current_line = 0;
  txt_buffer->num_of_lines = 1;
  txt_buffer->initialized = true;

  int size_x, size_y;
  int cursor_x, cursor_y;

  getmaxyx(stdscr, size_y, size_x);
  getyx(stdscr, cursor_y, cursor_x);
  (void)size_x;
  (void)cursor_x;

  // Select current line on screen
  attron(A_REVERSE);
  mvprintw(cursor_y, 0, "%s", txt_slc->current_line_ptr->content);

  if (cursor_y != size_y-2) move(cursor_y+1, 0);

  int k = 0;
  size_t lines_offset = 1;
  text* current_line_cpy = txt_slc->current_line_ptr;

  while (k != CTRL('u')) {
    move(cursor_y, 0);
    k = getch();

    // TODO scroll case

    if (k == KEY_UP || k == CTRL('x')) {
      // "From" > "to" case not implemented (yet?)
      if(lines_offset == 1) continue; 

      // Scroll case, not implemented yet
      if(cursor_y == 0) continue;

      // Out of bounds
      if(!txt_slc->current_line_ptr->prev_line) continue;
      
      // Unselect current line on screen
      attroff(A_REVERSE);
      mvprintw(cursor_y, 0, "%s", txt_slc->current_line_ptr->content);
      attron(A_REVERSE);

      txt_slc->current_line_ptr = txt_slc->current_line_ptr->prev_line;
      txt_slc->current_line_num -= 1;

      txt_buffer->current_line -= 1;
      txt_buffer->num_of_lines -= 1;

      cursor_y -= 1;
      lines_offset -= 1;
    } else if (k == KEY_DOWN || k == CTRL('c')) {
      // Out of bounds
      if (!txt_slc->current_line_ptr->next_line) continue;

      // Scroll case, not implemented yet
      if (cursor_y == size_y-2) continue;

      // Select next line on screen
      mvprintw(cursor_y+1, 0, "%s", txt_slc->current_line_ptr->next_line->content);

      txt_slc->current_line_ptr = txt_slc->current_line_ptr->next_line;
      txt_slc->current_line_num += 1;

      txt_buffer->current_line += 1;
      txt_buffer->num_of_lines += 1;

      cursor_y += 1;
      lines_offset += 1;
    }
  }

  // Write on txt buffer
  text* first_cell = new_txt_cell(current_line_cpy->content);
  if (!first_cell) {
    attroff(A_REVERSE);
    free(txt_buffer);
    return NULL;
  }

  txt_buffer->first_line = first_cell;

  text* prev_txt = txt_buffer->first_line;
  text* new_cell = first_cell;
  text** prev_next_addr = &(prev_txt->next_line);

  for(size_t i = 1; i < lines_offset; i++) {
    current_line_cpy = current_line_cpy->next_line;

    new_cell = new_txt_cell(current_line_cpy->content);
    if (!new_cell) {
      attroff(A_REVERSE);
      _destroy_txt(txt_buffer);
      return NULL;
    }
    new_cell->prev_line = prev_txt;
    *prev_next_addr = new_cell;

    prev_txt = new_cell;
    prev_next_addr = &(prev_txt->next_line);
  }

  txt_buffer->last_line = new_cell;
  attroff(A_REVERSE);

  return txt_buffer;
}

int paste_from_txt(text_head* head, text_slice* txt_slc, text_head* txt_buffer, syntax_engine* sytx) {
  if (!head || !txt_slc || !txt_slc->current_line_ptr ||
      !txt_buffer || !txt_buffer->first_line || !txt_buffer->last_line || !sytx) {
    return ERROR;
  }

  int cursor_x, cursor_y;
  getyx(stdscr, cursor_y, cursor_x);

  // Concatenate txt_buffer with txt at current line
  text* txt_aux = txt_slc->current_line_ptr->next_line;

  txt_buffer->first_line->prev_line = txt_slc->current_line_ptr;
  txt_buffer->last_line->next_line = txt_aux;

  txt_slc->current_line_ptr->next_line = txt_buffer->first_line;
  if (txt_aux) {
    txt_aux->prev_line = txt_buffer->last_line;
  } else {
    head->last_line = txt_buffer->last_line;
  }

  // Update num of lines
  head->num_of_lines += txt_buffer->num_of_lines;

  // Update screen buffer
  _display_txt(txt_slc->first_scr_line, sytx);
  move(cursor_y, cursor_x);

  return SUCCESS;
}

// End of class gui

// Misc functions
bool is_arrow(int k) {
  int arrow_types[] = {KEY_UP, KEY_DOWN, KEY_RIGHT, KEY_LEFT};
  size_t num_of_arr = 4;
  for (size_t i = 0;i < num_of_arr;i++) {
    if (k == arrow_types[i])
      return true;
  }
  return false;
} 

void swap_chr_ptr(char** a, char** b) {
  char *a_ = *a;
  *a = *b;
  *b = a_;
}

void swap_chr(char* a, char* b) {
  char a_ = *a;
  *a = *b;
  *b = a_;
}
