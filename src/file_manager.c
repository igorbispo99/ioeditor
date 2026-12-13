#include "default_config.h"
#include "file_manager.h"

int get_default_config_path(char* buf, size_t buf_size, const char* filename) {
  if (!buf || buf_size == 0) return ERROR;

  const char* home = getenv("HOME");
  if (!home || home[0] == '\0') return ERROR;

  int written;
  if (filename && filename[0] != '\0') {
    written = snprintf(buf, buf_size, "%s/.ioeditor/%s", home, filename);
  } else {
    written = snprintf(buf, buf_size, "%s/.ioeditor", home);
  }

  if (written < 0 || (size_t)written >= buf_size) {
    return ERROR;
  }

  return SUCCESS;
}

// Class text
text* new_txt_cell(char* txt_content) {
  const char* src = txt_content ? txt_content : "";
  text* new_cell = calloc(1, sizeof(text));
  if (!new_cell) return NULL;

  new_cell->next_line = NULL;
  new_cell->prev_line = NULL;
  new_cell->content = calloc(strlen(src) + 1, sizeof(char));
  if (!new_cell->content) {
    free(new_cell);
    return NULL;
  }
  strcpy(new_cell->content, src);

  return new_cell;
}

// Class file_io
int _show_txt(file* f) {
  if (!f || !f->txt_head) return ERROR;

  text* txt_crawler = f->txt_head->first_line;

  while(txt_crawler) {
    puts(txt_crawler->content);
    txt_crawler = txt_crawler->next_line;
  }

  return SUCCESS;
}

int _load_txt(file* f, char* filename) {
  if (!f || !filename) return ERROR;

  // Initializing text_head
  // TODO Code refactoring
  f->txt_head = (text_head*) calloc(1, sizeof(text_head));
  if (!f->txt_head) return ERROR;

  f->txt_head->first_line = NULL;
  f->txt_head->last_line = NULL;
  f->txt_head->num_of_lines = 0;
  f->txt_head->initialized = false;

  // Initializing file
  f->current_file = fopen(filename, "r");
  f->filename = strdup(filename);
  if (!f->filename) {
    _destroy_txt(f->txt_head);
    f->txt_head = NULL;
    return ERROR;
  }
  
  // File dont exists
  if (!f->current_file) {
    f->current_file = fopen(filename, "w+");
    
    if(!f->current_file) {
      _destroy_txt(f->txt_head);
      f->txt_head = NULL;
      free(f->filename);
      f->filename = NULL;
      return ERROR;
    }

    f->txt_head->first_line = new_txt_cell(" ");
    f->txt_head->last_line = f->txt_head->first_line;
    f->txt_head->current_line = 0;
    f->txt_head->num_of_lines = 1;

    f->txt_head->initialized = true;

    f->initialized = true;
    return SUCCESS;
  }

  f->initialized = true;
  // end of Initialization

  char* line_buffer = NULL;

  size_t char_num_dump = 0;

  // Case when the file only contains the '\0'
  if (getline(&line_buffer, &char_num_dump, f->current_file) == -1) {
    f->txt_head->num_of_lines = 1;
    f->txt_head->first_line  = new_txt_cell(" ");
    f->txt_head->last_line = f->txt_head->first_line;

  } else {
    f->txt_head->num_of_lines = 1;
    f->txt_head->first_line = new_txt_cell(line_buffer);
    f->txt_head->current_line = 0;
    
    text* prev_txt = f->txt_head->first_line;
    text* new_cell = f->txt_head->first_line;
    text** prev_next_addr = &(prev_txt->next_line);

    while(getline(&line_buffer, &char_num_dump, f->current_file) != -1) {
      
      new_cell = new_txt_cell(line_buffer);
      new_cell->prev_line = prev_txt;
      *prev_next_addr = new_cell;    

      prev_txt = new_cell;
      prev_next_addr = &(prev_txt->next_line);

      f->txt_head->num_of_lines += 1;
    }
    f->txt_head->last_line = new_cell;
  }

  f->txt_head->initialized = true;
  free(line_buffer);
  return SUCCESS;
}

int _destroy_txt(text_head* txt_head) {
  if (!txt_head) return SUCCESS;

  text* txt_crawler = txt_head->first_line;
  text* aux_txt;

  while (txt_crawler) {
    aux_txt = txt_crawler->next_line;
    free(txt_crawler->content);
    free(txt_crawler);

    txt_crawler = aux_txt;
  }

  free(txt_head);
  return SUCCESS;
}

int _destroy_file(file* f) {
  if (f) {
    _destroy_txt(f->txt_head);
    if (f->current_file) fclose(f->current_file);
    free(f->filename);
    free(f);
  }
  return SUCCESS;
}

int _write_file(file* f, char* filename) {
  if (!f || !f->txt_head || !filename) return ERROR;

  FILE* out_file = fopen(filename, "w+");
  if (!out_file) return ERROR;

  text* txt_crawler = f->txt_head->first_line;

  while (txt_crawler) {
    if (txt_crawler->content) {
      fputs(txt_crawler->content, out_file);
    }
    txt_crawler = txt_crawler->next_line;
  }

  fclose(out_file);
  return SUCCESS;
}

int _default_color(void) {
  char config_folder_name[4096];
  char config_file_name[4096];

  if (get_default_config_path(config_folder_name, sizeof(config_folder_name), NULL) == ERROR) {
    return ERROR;
  }
  if (get_default_config_path(config_file_name, sizeof(config_file_name), "default_color.ioc") == ERROR) {
    return ERROR;
  }
  
  struct stat st = {0};

  FILE* out_config; 
  
  if (stat(config_folder_name, &st) == -1) {
    if (mkdir(config_folder_name, 0700) == -1) {
      return ERROR;
    }
  } else {
    if ( (out_config = fopen(config_file_name, "r")) ) {
      fclose(out_config);
      return SUCCESS;
    }
  }
  
  // Copying default color scheme to $HOME/.ioeditor/default_color.ioc
  out_config = fopen(config_file_name, "w+");
  if (!out_config) return ERROR;
  
  fputs(DEFAULT_COLOR_IOC_, out_config);

  fclose(out_config);

  return SUCCESS;
}
