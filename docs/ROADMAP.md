# Roadmap

## Progress

- [x] C11 lexer and source-file CLI
- [x] AST construction and tree-walking execution
- [x] Number, string, boolean and null runtime values
- [x] `make`, `fixed`, assignment and compound assignment
- [x] `show` and string concatenation
- [x] Comparisons, logical operators and `check` alternatives
- [x] `loop`, `while`, `break`, `continue` and nested loop control
- [x] Automated exact-output tests for current behavior
- [ ] Lexical block/function scopes
- [x] Function declarations, parameters, calls, nested calls and per-call environments
- [x] Function return values via `give`
- [x] Recursion with configurable call-depth limit
- [ ] Broader lexical scope rules
- [x] Arrays, nested arrays, indexing, assignment, length, push and pop
- [x] Runtime object value, storage, ownership and cycle prevention
- [x] Object literals and one-level property access
- [ ] Object property assignment and chained nested property access
- [ ] Input via `ask`
- [ ] Standard library
- [ ] Interactive REPL

## Next milestone: objects

Implement object literals, property access and mutation while preserving Runtime ownership rules and the existing module boundaries.
