# Ensamblador IA-32 de una sola pasada (C99)
# Linux/macOS: make  ->  ./ensamblador
# Windows (MinGW + Git Bash o MSYS2): make  ->  ensamblador.exe
ifeq ($(origin CC),default)
  CC = gcc
endif
CFLAGS  ?= -Wall -Wextra -std=c99 -pedantic -O2
CPPFLAGS = -Iinclude
SRC      = $(wildcard src/*.c)
OBJ      = $(SRC:src/%.c=build/%.o)

ifeq ($(OS),Windows_NT)
  EXE = .exe
endif
BIN = ensamblador$(EXE)

.PHONY: all clean pruebas

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/%.o: src/%.c $(wildcard include/*.h) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

pruebas: $(BIN)
	sh pruebas/ejecutar_pruebas.sh

clean:
	rm -rf build $(BIN)
