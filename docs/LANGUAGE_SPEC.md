# HakLang language spec (implemented subset)

This document describes behavior present in the current parser/interpreter and covered by current tests. Tokens recognized by the lexer are not necessarily executable language features.

## Implemented

### Values and variables

Numeric literals, quoted string literals, `true`, `false`, and `null` can be used in expressions. Declare variables with `make`; declare constants with `fixed`. Assignments support `=`, `+=`, `-=`, `*=`, `/=`, and postfix `++` / `--` as statements.

Each Runtime Environment can contain at most 512 bindings. A further declaration reports a source-located limit error. Function calls use child environments with the same capacity.

```hk
make name = "Vach"
make count = 10
count += 2
count++
show "Hello " + name
```

`show` accepts an expression; comma-separated operands are concatenated without an inserted separator. Numeric arithmetic supports `+`, `-`, `*`, `/`, and `%`; division and modulo by zero and non-finite numeric results are errors. Binary operators are left-associative. Multiplication/division/modulo bind more tightly than addition/subtraction, then comparisons, `&&`, and `||`. Logical operators short-circuit. Comparisons (`==`, `!=`, `>`, `<`, `>=`, `<=`), logical `&&`, `||`, and unary `!` are parsed and evaluated.

### Functions

`create` declares a function with named parameters. Calls evaluate arguments from left to right and bind them in a fresh child environment. Function bodies can read globals and may call other functions. Argument count is checked. `give` returns a value immediately, including from inside a conditional block; a function without `give` returns `null`. Numbers, strings, booleans and `null` can be returned and used in expressions. Recursion and mutual recursion are supported up to a maximum call depth of 128. Calls beyond this limit report a runtime error.

```hk
create greet(name) {
    show "Hello, " + name
}

greet("Vach")

create sum(a, b) {
    give a + b
}
make result = sum(10, 20)
show result
```

### Arrays

Arrays can contain the currently supported runtime values, including nested arrays. Indexing is zero-based and requires a non-negative integer within range. Array index assignment mutates the array. `.length` returns the element count; `.push(value)` appends and `.pop()` removes and returns the last element. Popping an empty array and invalid indexing are runtime errors.

```hk
make values = [10, "hello", true, [7]]
values[0] = 99
values.push(20)
show values.length
show values.pop()
show values[3][0]
```

### Objects

Object literals accept identifier or quoted-string keys and values of existing Runtime types. Empty objects are supported. Properties can be read and assigned, including chained nested access and assignment. Assigning to a missing property adds it. Missing intermediate properties and reads/assignments through non-objects are runtime errors. Duplicate keys in an object literal are syntax errors.

```hk
make user = { name: "Vach", age: 22, active: true, scores: [8, 9] }
make empty = {}
show user.name
show user.age
show user.scores[1]
user.age = 23
user.address = { city: "Yerevan" }
user.address.city = "Gyumri"
show user.address.city
```

### Input and string operations

`ask()` reads one complete line from standard input and returns it as a string. An optional argument is printed as the prompt. Empty lines and EOF return an empty string. String `.length` reports the number of bytes; `.upper()` and `.lower()` return new strings using ASCII-only case conversion.

```hk
make name = ask("Name: ")
show "Hello " + name
make text = "Hello World"
show text.length
show text.upper()
show text.lower()
```

### Standard library

- Numeric: `abs(x)`, `round(x)` (half away from zero), `floor(x)`, `ceil(x)`, `sqrt(x)` (non-negative only), `min(a,b)`, `max(a,b)`, `pow(a,b)` (non-finite results error).
- Type/conversion: `type(x)` returns `number`, `string`, `boolean`, `null`, `array`, `object` or `function`. `to_number(x)` accepts numbers, booleans (1/0), and fully numeric finite strings. `to_string(x)` uses HakLang value display strings.
- Strings: `contains(text, search)` returns a boolean. `substring(text, start, length)` requires non-negative integer byte offsets fully within the string.

Arguments and types are validated; numeric results outside finite double range are errors. Strings are byte-oriented; ASCII case conversion does not provide Unicode case mapping.

### REPL

Run `./haklang` with no file argument. Variables persist between commands. `:help` displays command help and `:quit` exits. Balanced multiline blocks are accumulated; arbitrary incomplete syntax beyond balanced delimiters is not auto-completed.

### Conditions

```hk
check (count >= 10) {
    show "Enough"
} otherwise check (count > 0) {
    show "Some"
} otherwise {
    show "None"
}
```

Nested blocks and conditions are supported. Only the first matching alternative executes.

### Loops and control flow

```hk
loop (i = 0; i < 5; i++) {
    show i
}

make j = 0
while (j < 3) {
    show j
    j++
}
```

`break` and `continue` operate on the nearest active loop. Loop headers use semicolons. Ordinary statement terminators are not required; statements are parsed by their syntax and can be placed on separate lines.

## Not implemented

Object methods, classes, inheritance, delete, modules, Unicode-aware string indexing/casing, and block scope are not implemented. The REPL uses a simple delimiter-balancing multiline collector.
