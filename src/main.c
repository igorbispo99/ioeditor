#include "ui.h"

int main(int argc, char* argv[]) {
  if (argc != 2) {
    printf("Usage : %s <input file>\n", argv[0]);
    return ERROR;
  }

  file_io io = file_io_;
  gui g = gui_;
  syntax_engine stx = syntax_engine_;

  file* f = (file*) calloc(1, sizeof(file));
  if (!f) return ERROR;

  char* s = argv[1];

  if (io.load_txt(f, s) == ERROR) {
    io.destroy_file(f);
    return ERROR;
  }

  if (io.write_default_color() == ERROR) {
    io.destroy_file(f);
    return ERROR;
  }

  char config_path[4096];
  if (get_default_config_path(config_path, sizeof(config_path), "default_color.ioc") == ERROR ||
      stx.init(&stx, config_path, NULL) == ERROR) {
    io.destroy_file(f);
    stx.destroy(&stx);
    return ERROR;
  }

  g.run(f, &stx);

  io.destroy_file(f);
  stx.destroy(&stx);
  g.clean();

  return 0;
}
