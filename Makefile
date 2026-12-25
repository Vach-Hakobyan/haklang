CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
SRC = src/main.c src/lexer/lexer.c src/utils/error.c src/utils/alloc.c src/ast/ast.c src/parser/parser.c src/interpreter/interpreter.c src/runtime/value.c src/runtime/environment.c
OBJ = $(SRC:.c=.o)

.PHONY: all clean test sanitize
all: haklang

haklang: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) -lm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) haklang haklang-sanitize haklang-alloc-test haklang-alloc-sanitize tests/runtime_environment tests/runtime_objects tests/alloc_failures tests/runtime_environment-sanitize tests/runtime_objects-sanitize tests/alloc_failures-sanitize

tests/runtime_environment: tests/runtime_environment.c src/runtime/environment.c src/runtime/value.c src/utils/alloc.c
	$(CC) $(CFLAGS) -o $@ tests/runtime_environment.c src/runtime/environment.c src/runtime/value.c src/utils/alloc.c

tests/runtime_objects: tests/runtime_objects.c src/runtime/value.c src/utils/alloc.c
	$(CC) $(CFLAGS) -o $@ tests/runtime_objects.c src/runtime/value.c src/utils/alloc.c

tests/alloc_failures: tests/alloc_failures.c src/utils/alloc.c src/runtime/value.c src/runtime/environment.c src/lexer/lexer.c src/ast/ast.c src/parser/parser.c src/interpreter/interpreter.c
	$(CC) $(CFLAGS) -DHAKLANG_TEST_ALLOC -o $@ tests/alloc_failures.c src/utils/alloc.c src/runtime/value.c src/runtime/environment.c src/lexer/lexer.c src/ast/ast.c src/parser/parser.c src/interpreter/interpreter.c -lm

haklang-alloc-test: $(SRC)
	$(CC) $(CFLAGS) -DHAKLANG_TEST_ALLOC -o $@ $(SRC) -lm

haklang-sanitize: $(SRC)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -o $@ $(SRC) -lm

sanitize: haklang-sanitize
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -o tests/runtime_environment-sanitize tests/runtime_environment.c src/runtime/environment.c src/runtime/value.c src/utils/alloc.c
	$(CC) $(CFLAGS) -fsanitize=address,undefined -fno-omit-frame-pointer -o tests/runtime_objects-sanitize tests/runtime_objects.c src/runtime/value.c src/utils/alloc.c
	$(CC) $(CFLAGS) -DHAKLANG_TEST_ALLOC -fsanitize=address,undefined -fno-omit-frame-pointer -o tests/alloc_failures-sanitize tests/alloc_failures.c src/utils/alloc.c src/runtime/value.c src/runtime/environment.c src/lexer/lexer.c src/ast/ast.c src/parser/parser.c src/interpreter/interpreter.c -lm
	$(CC) $(CFLAGS) -DHAKLANG_TEST_ALLOC -fsanitize=address,undefined -fno-omit-frame-pointer -o haklang-alloc-sanitize $(SRC) -lm
	./tests/runtime_environment-sanitize
	./tests/runtime_objects-sanitize
	./tests/alloc_failures-sanitize
	sh ./tests/repl-alloc.sh ./haklang-alloc-sanitize
	HAKLANG_BIN=./haklang-sanitize HAKLANG_REPL_BIN=./haklang-sanitize ./tests/run.sh

test: haklang tests/runtime_environment tests/runtime_objects tests/alloc_failures haklang-alloc-test
	./tests/runtime_environment
	./tests/runtime_objects
	./tests/alloc_failures
	sh ./tests/repl-alloc.sh ./haklang-alloc-test
	./tests/run.sh

