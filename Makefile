CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
SRC = src/main.c src/lexer/lexer.c src/utils/error.c src/ast/ast.c src/parser/parser.c src/interpreter/interpreter.c src/runtime/value.c src/runtime/environment.c
OBJ = $(SRC:.c=.o)

.PHONY: all clean test
all: haklang

haklang: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) -lm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) haklang tests/runtime_environment tests/runtime_objects

tests/runtime_environment: tests/runtime_environment.c src/runtime/environment.c src/runtime/value.c
	$(CC) $(CFLAGS) -o $@ tests/runtime_environment.c src/runtime/environment.c src/runtime/value.c

tests/runtime_objects: tests/runtime_objects.c src/runtime/value.c
	$(CC) $(CFLAGS) -o $@ tests/runtime_objects.c src/runtime/value.c

test: haklang tests/runtime_environment tests/runtime_objects
	./tests/runtime_environment
	./tests/runtime_objects
	./tests/run.sh

