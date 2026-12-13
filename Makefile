IDIR=./include
CC=gcc
CXXFLAGS=-I$(IDIR) -O0 -g -Wall -Wpedantic
LIBS=-lm -lncurses

SRC=src
BIN=bin
ODIR=src/obj

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DESTDIR ?=

_DEPS= ui.h file_manager.h gui.h bot_bar.h syntax_engine.h
DEPS = $(patsubst %,$(IDIR)/%,$(_DEPS))

_OBJ =  file_manager.o main.o gui.o bot_bar.o syntax_engine.o
OBJ = $(patsubst %,$(ODIR)/%,$(_OBJ))
LIB_OBJ = $(patsubst %,$(ODIR)/%,file_manager.o gui.o bot_bar.o syntax_engine.o)

all : $(BIN)/main.out

$(ODIR)/%.o: $(SRC)/%.c $(DEPS)
				$(CC) -c -o $@ $< $(CXXFLAGS) 

$(BIN)/main.out : $(OBJ)
	$(CC) -o $@ $^ $(CXXFLAGS) $(LIBS)

$(BIN)/test_ioeditor.out : tests/test_ioeditor.c $(LIB_OBJ)
	$(CC) -o $@ $^ $(CXXFLAGS) $(LIBS)

.PHONY: clean install uninstall test

test: $(BIN)/main.out $(BIN)/test_ioeditor.out
	./$(BIN)/test_ioeditor.out
	python3 tests/test_pty.py

clean:
	rm -f $(ODIR)/*.o *~ core $(IDIR)/*~ 
	rm -f $(BIN)/*.out

install: $(BIN)/main.out
	install -d "$(DESTDIR)$(BINDIR)"
	install -m 0755 $(BIN)/main.out "$(DESTDIR)$(BINDIR)/ioe"

uninstall:
	rm -f "$(DESTDIR)$(BINDIR)/ioe"
