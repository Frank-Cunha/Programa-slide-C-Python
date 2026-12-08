# Compila a demonstração em terminal (slides) e a biblioteca dinâmica usada pelo Python.
#   make          -> compila tudo
#   make teste    -> roda os testes automáticos da estrutura
#   make web      -> compila e inicia a interface web (Flask)
#   make limpar   -> apaga os binários
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2

ifeq ($(OS),Windows_NT)
  EXE    = slides.exe
  LIB    = libslides.dll
  LDLIB  = -shared -static-libgcc
  PYTHON = python
  RM     = del /Q
else
  EXE    = slides
  LIB    = libslides.so
  LDLIB  = -shared -fPIC
  PYTHON = python3
  RM     = rm -f
endif

all: $(EXE) $(LIB)

$(EXE): main.c apresentacao.c apresentacao.h
	$(CC) $(CFLAGS) main.c apresentacao.c -o $(EXE)

$(LIB): apresentacao.c controller.c apresentacao.h controller.h
	$(CC) $(CFLAGS) $(LDLIB) apresentacao.c controller.c -o $(LIB)

teste: $(EXE)
	./$(EXE) teste

web: $(LIB)
	$(PYTHON) app.py

limpar:
	$(RM) $(EXE) $(LIB)

.PHONY: all teste web limpar
