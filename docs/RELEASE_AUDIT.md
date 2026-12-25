# HakLang 1.0 release audit

## Release checklist

- [x] Preserve the Lexer → Parser → AST → Interpreter → Runtime pipeline.
- [x] Implement modulo, short-circuit logic and checked numeric overflow behavior.
- [x] Add numeric, type, conversion and string standard-library functions.
- [x] Add a persistent-state REPL with `:help`, `:quit`, EOF handling and balanced multiline input.
- [x] Extend integration coverage for operators, standard-library errors, REPL persistence, input edge cases and malformed programs.
- [x] Run exact-output tests for existing language features and execute every example program.
- [x] Run the Runtime and interpreter suites under AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Fix a Runtime test's duplicate release and close a cross-container Array/Object cycle-prevention gap.
- [x] Document syntax, architecture, examples and known limitations.

## Known limitations

- Blocks do not create lexical scopes. Function calls create child environments; other statements use the current environment. Environments have a fixed capacity of 512 bindings.
- Strings, `length`, `contains` and `substring` are byte-oriented. Case conversion handles ASCII only.
- The REPL decides whether to collect more input by balancing delimiters and quotes; it does not recover every incomplete or malformed syntax form.
- Parser/AST allocation failures are not uniformly checked, and no allocator fault-injection test exists. Normal allocation and ownership paths pass ASan/UBSan, but this is not a proof that every out-of-memory path is safe.
- `value_copy` exposes allocation failure for strings as a null string pointer. Environment, container and variable-read paths detect it, but there is no allocator fault-injection suite.
- No classes, modules, object methods, deletion, Unicode operations or garbage collector.

## Verification record

On 2026-12-25, `make clean`, `make`, `make test`, and `make sanitize` all passed. The test runner reported `All HakLang tests passed.` in both standard and sanitizer runs. All nine example programs completed, including the input example with `Vach` supplied on stdin. The project is a Release 1.0 candidate with the limits above; it has not been tagged or committed.
