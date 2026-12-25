# HakLang contributor instructions

- Read `README.md`, `docs/LANGUAGE_SPEC.md`, `docs/ARCHITECTURE.md`, and `docs/ROADMAP.md` before changing language behavior.
- Preserve the existing Lexer → Parser → AST → Tree-Walking Interpreter → Runtime architecture. Extend the relevant module; do not replace the architecture for a feature task.
- Make focused changes and avoid unrelated edits to existing source or tests.
- Work incrementally: build after a meaningful module change, add executable tests for behavior, and run `make clean`, `make`, and `make test` before reporting a verified result.
- Inspect actual implementation and test output before describing a feature as implemented. Do not claim support based only on token definitions or AST enum entries.
- State known limitations and report failed or unrun commands plainly. Never claim completion when required behavior or tests remain incomplete.
