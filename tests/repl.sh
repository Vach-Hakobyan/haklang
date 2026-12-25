#!/bin/sh
set -eu
HAKLANG_BIN=${HAKLANG_BIN:-./haklang}
out=$(printf 'make x = 10\nshow x\nx += 5\nshow x\nshow type(x)\ncreate id(a) {\n give a\n}\nshow id(7)\nshow missing_name\nshow x\n:help\n:quit\n' | "$HAKLANG_BIN" 2>&1)
printf '%s\n' "$out" | grep -q '10$'
printf '%s\n' "$out" | grep -q '15$'
printf '%s\n' "$out" | grep -q 'number$'
printf '%s\n' "$out" | grep -q 'Type :help for commands.'
printf '%s\n' "$out" | grep -q '7$'
printf '%s\n' "$out" | grep -q 'undefined variable'
printf '%s\n' "$out" | grep -q '15$'
