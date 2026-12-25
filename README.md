# HakLang

HakLang is an interpreted programming language implemented in C11. Its current executable reads a `.hk` file, parses it into an AST, and runs it with a tree-walking interpreter.

## Build and run

```sh
make
./haklang examples/hello.hk
make test
make clean
```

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

The current implementation also supports `fixed`, booleans, `null`, arithmetic and comparison/logical operators, `while`, assignment operators, `break`, `continue`, arrays, objects, functions and recursion. `ask()` reads a line from stdin; strings provide `.length`, `.upper()` and `.lower()` (ASCII case conversion). See the [language spec](docs/LANGUAGE_SPEC.md) for the implemented subset and its limitations.

## Project notes

- [Architecture](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)
- [Contributor instructions](AGENTS.md)
