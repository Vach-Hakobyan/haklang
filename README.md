# HakLang

HakLang is an interpreted programming language implemented in C11. Its current executable reads a `.hk` file, parses it into an AST, and runs it with a tree-walking interpreter.

## Build and run

```sh
make
./haklang examples/hello.hk
./haklang examples/realistic.hk
./haklang examples/showcase.hk   # run the interactive language showcase
./haklang          # start REPL
make test
make sanitize      # optional ASan/UBSan build and test
make clean
```

Source files use the `.hk` extension. The REPL preserves variables across commands, supports balanced multiline blocks, and provides `:help` and `:quit`. EOF exits safely.

The tested build uses GCC 15.2.0 with `-std=c11 -Wall -Wextra -Wpedantic` on Linux x86_64 (WSL2). `make sanitize` runs AddressSanitizer and UndefinedBehaviorSanitizer suites, including test-only allocator failure injection. The failure controls are compiled only into dedicated test binaries; other compilers and operating systems have not been validated.

## Working syntax

```hk
make name = "Vach"
make age = 22
show "Hello " + name
check (age >= 18) {
    show "Adult"
} otherwise {
    show "Minor"
}
loop (i = 0; i < 3; i++) {
    show i
}
```

The implementation also supports `fixed`, booleans, `null`, arithmetic and comparison/logical operators, `while`, assignment operators, `break`, `continue`, arrays, objects, functions, recursion, and `ask()`. Standard functions include numeric helpers, type/conversion helpers, `contains`, and byte-based `substring`. Strings provide `.length`, `.upper()` and `.lower()` using ASCII case conversion. The spec documents exact behavior and limitations. See the [language spec](docs/LANGUAGE_SPEC.md) for the implemented subset and its limitations.

## Project notes

- [Architecture](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)
- [Release audit and known limitations](docs/RELEASE_AUDIT.md)
- [Contributor instructions](AGENTS.md)
