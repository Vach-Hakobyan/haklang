# HakLang 1.0 release audit

## Release checklist

- [x] Preserve the Lexer → Parser → AST → Interpreter → Runtime pipeline.
- [x] Implement modulo, short-circuit logic and checked numeric overflow behavior.
- [x] Add numeric, type, conversion and string standard-library functions.
- [x] Add a persistent-state REPL with `:help`, `:quit`, EOF handling and balanced multiline input.
- [x] Extend integration coverage for operators, standard-library errors, REPL persistence, input edge cases and malformed programs.
- [x] Route heap allocation through checked wrappers and make Parser/AST failure cleanup testable.
- [x] Sweep test-only allocation failures through Parser/AST, Runtime, Interpreter strings, input, file loading and REPL retention.
- [x] Report the 512-binding Environment limit distinctly from duplicate declarations and allocation failures.
- [x] Guard allocation-size arithmetic, finite-number operations, bounded source parsing and index conversions.
- [x] Prevent Array/Object reference counts from wrapping and propagate failed retains through Runtime and Environment copies.
- [x] Run exact-output tests for existing language features and execute every example program.
- [x] Run the Runtime and interpreter suites under AddressSanitizer and UndefinedBehaviorSanitizer.
- [x] Fix a Runtime test's duplicate release and close a cross-container Array/Object cycle-prevention gap.
- [x] Document syntax, architecture, examples and known limitations.

## Known limitations

- Blocks do not create lexical scopes. Function calls create child environments; other statements use the current environment. Environments have a fixed capacity of 512 bindings.
- Strings, `length`, `contains` and `substring` are byte-oriented. Case conversion handles ASCII only.
- The REPL decides whether to collect more input by balancing delimiters and quotes; it does not recover every incomplete or malformed syntax form.
- Allocator fault injection is compiled only into dedicated test binaries with `HAKLANG_TEST_ALLOC`; the normal executable has no failure-control API.
- `value_copy` exposes string-copy allocation failure and container-retain overflow as a null pointer in the corresponding Value field. Internal Environment, container and variable-read paths detect failed copies; direct Runtime API callers must check `value_copy_succeeded` or the operation result.
- AST parsing and freeing are recursive. Extreme source nesting can exhaust the C stack; function calls are capped at 128 by default.
- The tested build uses GCC 15.2.0 with `-std=c11 -Wall -Wextra -Wpedantic` on Linux x86_64 (WSL2). Other compilers and operating systems have not been validated.
- No classes, modules, object methods, deletion, Unicode operations or garbage collector.

## Verification record

On 2026-12-25, `make clean`, `make`, `make test`, and `make sanitize` all passed. The standard and sanitizer test runners reported `All HakLang tests passed.` Runtime, Parser/AST, Interpreter, input, file-reader and REPL allocation-failure tests passed. All nine examples completed, including input with `Vach` on stdin. The project is a Release 1.0 candidate with the limits above; it has not been tagged or committed.
