# HakLang language spec (implemented subset)

This document describes behavior present in the current parser/interpreter and covered by current tests. Tokens recognized by the lexer are not necessarily executable language features.

## Implemented

### Values and variables

Numeric literals, quoted string literals, `true`, `false`, and `null` can be used in expressions. Declare variables with `make`; declare constants with `fixed`. Assignments support `=`, `+=`, `-=`, `*=`, `/=`, and postfix `++` / `--` as statements.

```hk
make name = "Vach"
make count = 10
count += 2
count++
show "Hello " + name
```

`show` accepts an expression; comma-separated operands are parsed as concatenation. Numeric arithmetic includes `+`, `-`, `*`, `/`, and `%` in the parser, though runtime behavior should be covered before relying on less-tested combinations. Comparisons (`==`, `!=`, `>`, `<`, `>=`, `<=`), logical `&&`, `||`, and unary `!` are parsed and evaluated.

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

Although the lexer recognizes some related keywords, executable support is not implemented for object methods, classes, inheritance, delete, or a REPL. These must not be assumed to work.
