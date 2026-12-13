#include "syntax_engine.h"
#include "gui.h"

void print_char_color(char c, int pos_y, int pos_x, int color_pair_n){
  attron(COLOR_PAIR(color_pair_n));
  mvaddch(pos_y, pos_x, (unsigned char)c);
  attroff(COLOR_PAIR(color_pair_n)); 
}

bool is_operator(char c) {
  const char operators[] = {'+','-','=','*','!','<','>','|','&'};
  size_t num_of_operators = sizeof(operators) / sizeof(operators[0]);

  for (size_t i = 0; i < num_of_operators; i++) {
    if (operators[i] == c)
      return true;
  }

  return false;
}

bool is_a_special_word(char* word, syntax_engine* sytx) {
  if (!word || !sytx || !sytx->wrd_lst || !sytx->wrd_lst->words || *word == '\n') {
    return false;
  }
  size_t limit = sytx->wrd_lst->num_of_words;
  for (size_t i = 0; i < limit; i++) {
    if (sytx->wrd_lst->words[i] && !strcmp(word, sytx->wrd_lst->words[i]))
      return true;
  }
  return false;
}

char** extract_words(char* str_in, size_t* num_of_words) {
  if (num_of_words) *num_of_words = 0;
  if (!str_in) return NULL;

  size_t capacity = 64;
  size_t count = 0;
  char** wrds_list = calloc(capacity, sizeof(char*));
  if (!wrds_list) return NULL;

  char* token = strtok(str_in, " \t\n\r");
  while (token != NULL) {
    if (count + 1 >= capacity) {
      size_t new_cap = capacity * 2;
      char** grown = realloc(wrds_list, new_cap * sizeof(char*));
      if (!grown) break;
      memset(grown + capacity, 0, (new_cap - capacity) * sizeof(char*));
      wrds_list = grown;
      capacity = new_cap;
    }
    wrds_list[count++] = token;
    token = strtok(NULL, " \t\n\r");
  }

  if (num_of_words) *num_of_words = count;
  return wrds_list;
}

char* return_char_pos (char* str, char c) {
  if (!str) return NULL;
  size_t limit = strlen(str);

  for (size_t i = 0; i < limit; i++) {
    if (str[i] == c)
      return &(str[i]);
  }

  return NULL;
}
 
short eval_color (char* color_name) {
  if (!color_name) return -1;
  if (!strcmp(color_name, "RED")) return COLOR_RED;
  if (!strcmp(color_name, "BLUE")) return COLOR_BLUE;
  if (!strcmp(color_name, "YELLOW")) return COLOR_YELLOW;
  if (!strcmp(color_name, "WHITE")) return COLOR_WHITE;
  if (!strcmp(color_name, "CYAN")) return COLOR_CYAN;
  if (!strcmp(color_name, "GREEN")) return COLOR_GREEN;
  if (!strcmp(color_name, "MAGENTA")) return COLOR_MAGENTA;
  if (!strcmp(color_name, "BLACK")) return COLOR_BLACK;
  return -1;
}

int eval_color_type (char* color_type) {
  if (!color_type) return -2;
  if (*color_type == ';') return WORDS;
  if (!strcmp(color_type, "function") || !strcmp(color_type, "function\n")) return FUNCTION;
  if (!strcmp(color_type, "quotes") || !strcmp(color_type, "quotes\n")) return QUOTES;
  if (!strcmp(color_type, "operator") || !strcmp(color_type, "operator\n")) return OPERATOR;
  if (!strcmp(color_type, "background") || !strcmp(color_type, "background\n")) return BACKGROUND;
  if (!strcmp(color_type, "numbers") || !strcmp(color_type, "numbers\n")) return NUMBERS;
  return -2;
}

void error_color_file(char* filename) {
  fprintf(stderr, "Erro abrindo o arquivo de color scheme \"%s\" . \n", filename ? filename : "(null)");
}

int _init_syntax_engine (syntax_engine* sytx, char* dict_name,
    text_slice* txt_slc) {
  if (!sytx || !dict_name) return ERROR;

  FILE* dict = fopen(dict_name, "r");
  if (!dict) return ERROR;

  // Set sensible defaults in case optional categories are omitted
  sytx->wrd_lst = NULL;
  sytx->op_color = COLOR_RED;
  sytx->func_color = COLOR_GREEN;
  sytx->quotes_color = COLOR_WHITE;
  sytx->back_color = COLOR_BLACK;
  sytx->num_color = COLOR_MAGENTA;

  char* line_buffer = NULL;
  char* separator_pos = NULL;

  size_t char_num_dump = 0;
  size_t num_of_words = 0;

  while (getline(&line_buffer, &char_num_dump, dict) != -1) {
    // Strip trailing CR/LF for consistent parsing
    size_t line_len = strlen(line_buffer);
    while (line_len > 0 && (line_buffer[line_len - 1] == '\n' || line_buffer[line_len - 1] == '\r')) {
      line_buffer[--line_len] = '\0';
    }
    if (line_len == 0) continue;

    separator_pos = return_char_pos(line_buffer, ':');
    if (!separator_pos || *(separator_pos + 1) == '\0') {
      error_color_file(line_buffer);
      free(line_buffer);
      fclose(dict);
      _destroy_syntax_engine(sytx);
      return ERROR;
    }

    *separator_pos = '\0';
    short current_color = eval_color(line_buffer);
    if (current_color == -1) {
      error_color_file(line_buffer);
      free(line_buffer);
      fclose(dict);
      _destroy_syntax_engine(sytx);
      return ERROR;
    }

    int color_type = eval_color_type(separator_pos + 1);
    if (color_type == -2) {
      error_color_file(separator_pos + 1);
      free(line_buffer);
      fclose(dict);
      _destroy_syntax_engine(sytx);
      return ERROR;
    }

    switch (color_type) {
      case FUNCTION:
        sytx->func_color = current_color;
        continue;
      case OPERATOR:
        sytx->op_color = current_color;
        continue;
      case QUOTES:
        sytx->quotes_color = current_color;
        continue;
      case BACKGROUND:
        sytx->back_color = current_color;
        continue;
      case NUMBERS:
        sytx->num_color = current_color;
        continue;
      default: // case WORDS
        if (sytx->wrd_lst) {
          error_color_file(line_buffer);
          free(line_buffer);
          fclose(dict);
          _destroy_syntax_engine(sytx);
          return ERROR;
        }
        sytx->wrd_lst = calloc(1, sizeof(word_list));
        if (!sytx->wrd_lst) {
          free(line_buffer);
          fclose(dict);
          return ERROR;
        }
        sytx->wrd_lst->color = current_color;
        sytx->wrd_lst->raw_words = strdup(separator_pos + 2);
        sytx->wrd_lst->words = extract_words(sytx->wrd_lst->raw_words, &num_of_words);
        sytx->wrd_lst->num_of_words = num_of_words;
    }
  }

  free(line_buffer);
  fclose(dict);
  sytx->dict_file = NULL;
  sytx->scr_txt = txt_slc;

  return SUCCESS;
}

int _print_line_color (syntax_engine* sytx, char* str_line,
    int pos_y, int pos_x) {
  if (!sytx || !str_line) return ERROR;

  size_t num_of_words = 0;
  size_t str_size = strlen(str_line);
  char* str_copy = strdup(str_line);
  if (!str_copy) return ERROR;

  char** get_words_addr = extract_words(str_copy, &num_of_words);
  if (!get_words_addr) {
    free(str_copy);
    return ERROR;
  }

  bool is_open_quotes = false;

  for (size_t i = (pos_x >= 0 ? (size_t)pos_x : 0), j = 0; i < str_size; i++) {
    while (j + 1 < num_of_words && str_copy + i >= get_words_addr[j + 1]) {
      j += 1;
    }

    if (str_line[i] == '\'' || str_line[i] == '\"') is_open_quotes = !is_open_quotes;
    if (is_open_quotes) attron(A_BOLD);

    bool in_word = (num_of_words > 0 && str_copy[i] != '\0' && str_copy + i >= get_words_addr[j]);

    if (isdigit((unsigned char)str_line[i])) {
      print_char_color(str_line[i], pos_y, (int)i, NUMBERS);
    } else if (in_word && is_a_special_word(get_words_addr[j], sytx)) {
      print_char_color(str_line[i], pos_y, (int)i, WORDS);
    } else if (is_operator(str_line[i])) {
      print_char_color(str_line[i], pos_y, (int)i, OPERATOR);
    } else {
      print_char_color(str_line[i], pos_y, (int)i, DEFAULT_COLOR);
    }

    if (!is_open_quotes) attroff(A_BOLD);
  }

  attroff(A_BOLD);
  free(get_words_addr);
  free(str_copy);
  return SUCCESS;
}

int _init_color_pairs(syntax_engine* sytx) {
  if (!sytx) return ERROR;

  short words_color = sytx->wrd_lst ? sytx->wrd_lst->color : COLOR_WHITE;
  /* ANSI color 0 (COLOR_BLACK) is often themed as gray (e.g. macOS Clear Dark);
     xterm-256 color 16 is fixed RGB #000000. */
  short back_color = (sytx->back_color == COLOR_BLACK && COLORS >= 256)
                       ? 16
                       : sytx->back_color;

  init_pair(WORDS, words_color, back_color);
  init_pair(NUMBERS, sytx->num_color, back_color);
  init_pair(FUNCTION, sytx->func_color, back_color);
  init_pair(QUOTES, sytx->quotes_color, back_color);
  init_pair(OPERATOR, sytx->op_color, back_color);

  init_pair(DEFAULT_COLOR, COLOR_WHITE, back_color);
  return SUCCESS;
}

int _destroy_syntax_engine(syntax_engine* sytx) {
  if (!sytx) return SUCCESS;

  if (sytx->dict_file) {
    fclose(sytx->dict_file);
    sytx->dict_file = NULL;
  }

  if (sytx->wrd_lst) {
    free(sytx->wrd_lst->raw_words);
    free(sytx->wrd_lst->words);
    free(sytx->wrd_lst);
    sytx->wrd_lst = NULL;
  }

  return SUCCESS;
}

