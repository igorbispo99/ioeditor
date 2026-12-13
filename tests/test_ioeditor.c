#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ui.h"

static int tests_run = 0;

#define RUN_TEST(fn)                                                           \
  do {                                                                         \
    printf("  running %s...\n", #fn);                                          \
    fn();                                                                      \
    tests_run++;                                                               \
  } while (0)

static void make_temp_dir(char* buf, size_t size) {
  snprintf(buf, size, "/tmp/ioeditor_test_XXXXXX");
  assert(mkdtemp(buf) != NULL);
}

static void test_is_operator_no_oob(void) {
  const char ops[] = {'+', '-', '=', '*', '!', '<', '>', '|', '&'};
  for (size_t i = 0; i < sizeof(ops); i++) {
    assert(is_operator(ops[i]) == true);
  }

  /* Regression test for missing NUL terminator causing letters like 'i' to match */
  for (int c = 'a'; c <= 'z'; c++) {
    assert(is_operator((char)c) == false);
  }
  for (int c = 'A'; c <= 'Z'; c++) {
    assert(is_operator((char)c) == false);
  }
  for (int c = '0'; c <= '9'; c++) {
    assert(is_operator((char)c) == false);
  }
  assert(is_operator(' ') == false);
  assert(is_operator('\n') == false);
  assert(is_operator('\0') == false);
}

static void test_eval_color_and_type(void) {
  assert(eval_color("RED") == COLOR_RED);
  assert(eval_color("BLUE") == COLOR_BLUE);
  assert(eval_color("YELLOW") == COLOR_YELLOW);
  assert(eval_color("WHITE") == COLOR_WHITE);
  assert(eval_color("CYAN") == COLOR_CYAN);
  assert(eval_color("GREEN") == COLOR_GREEN);
  assert(eval_color("MAGENTA") == COLOR_MAGENTA);
  assert(eval_color("BLACK") == COLOR_BLACK);
  assert(eval_color("PURPLE") == -1);
  assert(eval_color(NULL) == -1);

  assert(eval_color_type(";int char") == WORDS);
  assert(eval_color_type("function") == FUNCTION);
  assert(eval_color_type("function\n") == FUNCTION);
  assert(eval_color_type("quotes") == QUOTES);
  assert(eval_color_type("quotes\n") == QUOTES);
  assert(eval_color_type("operator") == OPERATOR);
  assert(eval_color_type("background") == BACKGROUND);
  assert(eval_color_type("numbers") == NUMBERS);
  assert(eval_color_type("unknown") == -2);
  assert(eval_color_type(NULL) == -2);
}

static void test_return_char_pos_and_extract_words(void) {
  char sample[] = "YELLOW:function";
  char* pos = return_char_pos(sample, ':');
  assert(pos != NULL);
  assert(*pos == ':');
  assert(return_char_pos(sample, '@') == NULL);
  assert(return_char_pos(NULL, ':') == NULL);

  size_t count = 99;
  char words_buf[] = "  int   char\treturn\n";
  char** words = extract_words(words_buf, &count);
  assert(words != NULL);
  assert(count == 3);
  assert(strcmp(words[0], "int") == 0);
  assert(strcmp(words[1], "char") == 0);
  assert(strcmp(words[2], "return") == 0);
  free(words);

  /* Dynamic growth beyond initial capacity of 64 */
  char many_buf[1024];
  many_buf[0] = '\0';
  for (int i = 0; i < 80; i++) {
    strcat(many_buf, "kw ");
  }
  char** many = extract_words(many_buf, &count);
  assert(many != NULL);
  assert(count == 80);
  assert(strcmp(many[79], "kw") == 0);
  free(many);

  assert(extract_words(NULL, &count) == NULL);
  assert(count == 0);
}

static void test_syntax_engine_init_and_destroy(void) {
  char tmpdir[128];
  make_temp_dir(tmpdir, sizeof(tmpdir));

  char cfg_path[256];
  snprintf(cfg_path, sizeof(cfg_path), "%s/theme.ioc", tmpdir);

  /* Valid config with leading space in words and no trailing newline on last line */
  FILE* fp = fopen(cfg_path, "w");
  assert(fp != NULL);
  fputs("YELLOW:; int return while\n"
        "GREEN:function\n"
        "RED:operator\n"
        "MAGENTA:numbers", fp);
  fclose(fp);

  syntax_engine stx = syntax_engine_;
  assert(stx.init(&stx, cfg_path, NULL) == SUCCESS);
  assert(stx.wrd_lst != NULL);
  assert(stx.wrd_lst->color == COLOR_YELLOW);
  assert(stx.wrd_lst->num_of_words == 3);
  assert(stx.op_color == COLOR_RED);
  assert(stx.func_color == COLOR_GREEN);
  assert(stx.num_color == COLOR_MAGENTA);
  assert(stx.back_color == COLOR_BLACK); /* default preserved */

  assert(is_a_special_word("int", &stx) == true);
  assert(is_a_special_word("return", &stx) == true);
  assert(is_a_special_word("while", &stx) == true);
  assert(is_a_special_word("printf", &stx) == false);
  assert(is_a_special_word(NULL, &stx) == false);

  assert(stx.destroy(&stx) == SUCCESS);
  assert(stx.destroy(&stx) == SUCCESS); /* idempotent */

  /* Invalid config must return ERROR without leaking */
  char bad_path[256];
  snprintf(bad_path, sizeof(bad_path), "%s/bad.ioc", tmpdir);
  fp = fopen(bad_path, "w");
  assert(fp != NULL);
  fputs("NOTACOLOR:operator\n", fp);
  fclose(fp);

  syntax_engine bad_stx = syntax_engine_;
  assert(bad_stx.init(&bad_stx, bad_path, NULL) == ERROR);
  assert(bad_stx.init(&bad_stx, "/nonexistent/path/theme.ioc", NULL) == ERROR);

  remove(cfg_path);
  remove(bad_path);
  rmdir(tmpdir);
}

static void test_file_manager_lifecycle(void) {
  char tmpdir[128];
  make_temp_dir(tmpdir, sizeof(tmpdir));

  file_io io = file_io_;

  /* 1. Missing file creates 1-line buffer with valid first_line and last_line */
  char new_path[256];
  snprintf(new_path, sizeof(new_path), "%s/created.txt", tmpdir);
  file* f_new = calloc(1, sizeof(file));
  assert(io.load_txt(f_new, new_path) == SUCCESS);
  assert(f_new->initialized == true);
  assert(f_new->txt_head->num_of_lines == 1);
  assert(f_new->txt_head->first_line != NULL);
  assert(f_new->txt_head->last_line == f_new->txt_head->first_line);
  io.destroy_file(f_new);

  /* 2. Empty 0-byte file sets last_line = first_line */
  char empty_path[256];
  snprintf(empty_path, sizeof(empty_path), "%s/empty.txt", tmpdir);
  FILE* fp = fopen(empty_path, "w");
  assert(fp != NULL);
  fclose(fp);

  file* f_empty = calloc(1, sizeof(file));
  assert(io.load_txt(f_empty, empty_path) == SUCCESS);
  assert(f_empty->txt_head->num_of_lines == 1);
  assert(f_empty->txt_head->last_line == f_empty->txt_head->first_line);
  io.destroy_file(f_empty);

  /* 3. Single-line file sets last_line = first_line */
  char one_path[256];
  snprintf(one_path, sizeof(one_path), "%s/one.txt", tmpdir);
  fp = fopen(one_path, "w");
  assert(fp != NULL);
  fputs("single line\n", fp);
  fclose(fp);

  file* f_one = calloc(1, sizeof(file));
  assert(io.load_txt(f_one, one_path) == SUCCESS);
  assert(f_one->txt_head->num_of_lines == 1);
  assert(f_one->txt_head->last_line == f_one->txt_head->first_line);
  assert(strcmp(f_one->txt_head->first_line->content, "single line\n") == 0);
  io.destroy_file(f_one);

  /* 4. Multi-line load + write round-trip */
  char multi_path[256];
  snprintf(multi_path, sizeof(multi_path), "%s/multi.txt", tmpdir);
  fp = fopen(multi_path, "w");
  assert(fp != NULL);
  fputs("line 1\nline 2\nline 3\n", fp);
  fclose(fp);

  file* f_multi = calloc(1, sizeof(file));
  assert(io.load_txt(f_multi, multi_path) == SUCCESS);
  assert(f_multi->txt_head->num_of_lines == 3);
  assert(strcmp(f_multi->txt_head->first_line->content, "line 1\n") == 0);
  assert(strcmp(f_multi->txt_head->last_line->content, "line 3\n") == 0);
  assert(f_multi->txt_head->last_line->prev_line->prev_line == f_multi->txt_head->first_line);

  char out_path[256];
  snprintf(out_path, sizeof(out_path), "%s/out.txt", tmpdir);
  assert(io.write_file(f_multi, out_path) == SUCCESS);
  io.destroy_file(f_multi);

  file* f_roundtrip = calloc(1, sizeof(file));
  assert(io.load_txt(f_roundtrip, out_path) == SUCCESS);
  assert(f_roundtrip->txt_head->num_of_lines == 3);
  assert(strcmp(f_roundtrip->txt_head->last_line->content, "line 3\n") == 0);
  io.destroy_file(f_roundtrip);

  /* 5. NULL / partial destroy safety */
  io.destroy_file(NULL);
  file* f_partial = calloc(1, sizeof(file));
  io.destroy_file(f_partial);

  remove(new_path);
  remove(empty_path);
  remove(one_path);
  remove(multi_path);
  remove(out_path);
  rmdir(tmpdir);
}

static void test_default_config_and_home_safety(void) {
  char tmpdir[128];
  make_temp_dir(tmpdir, sizeof(tmpdir));

  const char* orig_home = getenv("HOME");
  char* saved_home = orig_home ? strdup(orig_home) : NULL;

  assert(setenv("HOME", tmpdir, 1) == 0);

  char path_buf[512];
  assert(get_default_config_path(path_buf, sizeof(path_buf), "default_color.ioc") == SUCCESS);
  char expected[512];
  snprintf(expected, sizeof(expected), "%s/.ioeditor/default_color.ioc", tmpdir);
  assert(strcmp(path_buf, expected) == 0);
  /* Ensure HOME was not mutated */
  assert(strcmp(getenv("HOME"), tmpdir) == 0);

  /* Small buffer rejection */
  char tiny[4];
  assert(get_default_config_path(tiny, sizeof(tiny), "default_color.ioc") == ERROR);

  file_io io = file_io_;
  /* First call creates ~/.ioeditor/default_color.ioc, second call succeeds idempotently */
  assert(io.write_default_color() == SUCCESS);
  assert(io.write_default_color() == SUCCESS);

  syntax_engine stx = syntax_engine_;
  assert(stx.init(&stx, path_buf, NULL) == SUCCESS);
  assert(is_a_special_word("#include", &stx) == true);
  assert(is_a_special_word("return", &stx) == true);
  stx.destroy(&stx);

  remove(expected);
  char dir_buf[512];
  snprintf(dir_buf, sizeof(dir_buf), "%s/.ioeditor", tmpdir);
  rmdir(dir_buf);
  rmdir(tmpdir);

  if (saved_home) {
    setenv("HOME", saved_home, 1);
    free(saved_home);
  }
}

static void test_gui_scroll_and_is_arrow(void) {
  text* l1 = new_txt_cell("one\n");
  text* l2 = new_txt_cell("two\n");
  text* l3 = new_txt_cell("three\n");
  l1->next_line = l2;
  l2->prev_line = l1;
  l2->next_line = l3;
  l3->prev_line = l2;

  /* Clamps cleanly instead of returning NULL */
  assert(_scroll_txt(0, l1) == l1);
  assert(_scroll_txt(1, l1) == l2);
  assert(_scroll_txt(10, l1) == l3);
  assert(_scroll_txt(-1, l3) == l2);
  assert(_scroll_txt(-10, l3) == l1);
  assert(_scroll_txt(5, NULL) == NULL);

  assert(is_arrow(KEY_UP) == true);
  assert(is_arrow(KEY_DOWN) == true);
  assert(is_arrow(KEY_LEFT) == true);
  assert(is_arrow(KEY_RIGHT) == true);
  assert(is_arrow('a') == false);

  text_head* th = calloc(1, sizeof(text_head));
  th->first_line = l1;
  th->last_line = l3;
  th->num_of_lines = 3;
  _destroy_txt(th);
}

int main(void) {
  printf("Running ioeditor C unit tests:\n");
  RUN_TEST(test_is_operator_no_oob);
  RUN_TEST(test_eval_color_and_type);
  RUN_TEST(test_return_char_pos_and_extract_words);
  RUN_TEST(test_syntax_engine_init_and_destroy);
  RUN_TEST(test_file_manager_lifecycle);
  RUN_TEST(test_default_config_and_home_safety);
  RUN_TEST(test_gui_scroll_and_is_arrow);
  printf("All %d unit tests passed!\n", tests_run);
  return 0;
}
