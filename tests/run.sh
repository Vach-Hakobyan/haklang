#!/bin/sh
set -eu
check() { actual=$(./haklang "$1"); if [ "$actual" != "$2" ]; then printf 'FAIL %s\nexpected:\n%s\nactual:\n%s\n' "$1" "$2" "$actual" >&2; exit 1; fi; }
check tests/assign.hk '34.5
0'
check tests/loops.hk '0
1
2
3
4
0
1
2
0
2
1
3
2
4
2'
check tests/break.hk '1
2'
check tests/continue.hk '0
1
3
4'
check tests/nested-break.hk '0
10'
check tests/nested-continue.hk '0
2
10
12'
check tests/zero-loop.hk 'done'
check tests/conditions.hk 'Adult
fallback
logic
comparison
nested'
check tests/functions.hk 'Hello, Vach!
30
Hello, nested!
outside'
check tests/function-returns.hk '30
100
text
true
null
Positive
19'
check tests/recursion.hk '120
21
10
24
true
true'
check tests/arrays.hk '0
10
20
30
99
3
4
40
3
one
10
hello
true
null
7
55'
check tests/objects-basic.hk 'empty-ok
Vach
22
true
null
9
<object>'
check tests/strings.hk '11
HELLO WORLD
hello world
Hello World
0

Hello World'
ask_output=$(printf 'Vach\n' | ./haklang tests/ask.hk)
if [ "$ask_output" != 'Enter: Hello Vach' ]; then echo "ask prompt/output mismatch: $ask_output" >&2; exit 1; fi
empty_output=$(printf '\n' | ./haklang tests/ask-length.hk)
[ "$empty_output" = '0' ] || { echo "empty input mismatch: $empty_output" >&2; exit 1; }
eof_output=$(./haklang tests/ask-length.hk </dev/null)
[ "$eof_output" = '0' ] || { echo "EOF input mismatch: $eof_output" >&2; exit 1; }
long_output=$(awk 'BEGIN { for(i=0;i<6000;i++) printf "x"; print "" }' | ./haklang tests/ask-length.hk)
[ "$long_output" = '6000' ] || { echo "long input mismatch: $long_output" >&2; exit 1; }
for program in tests/string-invalid-method.hk tests/string-invalid-type.hk; do
 if ./haklang "$program" >tests/string.out 2>tests/string.err; then echo "$program unexpectedly succeeded" >&2; exit 1; fi
done
./haklang tests/string-invalid-method.hk >/dev/null 2>tests/string.err || true
grep -q "unknown string method 'trim'" tests/string.err
./haklang tests/string-invalid-type.hk >/dev/null 2>tests/string.err || true
grep -q 'method receiver must be a string or array' tests/string.err
rm -f tests/string.out tests/string.err
check tests/objects-nested.hk 'Yerevan
Gyumri
3100
true
Vanadzor
Ani
Dilijan'
check tests/object-chained-property.hk 'Yerevan'
for program in tests/object-invalid-property.hk tests/object-missing-property.hk tests/object-duplicate-key.hk tests/object-cycle.hk tests/object-invalid-assignment.hk; do
  if ./haklang "$program" >tests/object.out 2>tests/object.err; then echo "$program unexpectedly succeeded" >&2; exit 1; fi
done
./haklang tests/object-invalid-property.hk >/dev/null 2>tests/object.err || true
grep -q 'property access requires an object or array' tests/object.err
./haklang tests/object-missing-property.hk >/dev/null 2>tests/object.err || true
grep -q "object property 'age' does not exist" tests/object.err
./haklang tests/object-duplicate-key.hk >/dev/null 2>tests/object.err || true
grep -q "duplicate object key 'age'" tests/object.err
./haklang tests/object-cycle.hk >/dev/null 2>tests/object.err || true
grep -q 'cyclic value' tests/object.err
./haklang tests/object-invalid-assignment.hk >/dev/null 2>tests/object.err || true
grep -q 'property assignment requires an object' tests/object.err
./haklang tests/object-chained-property.hk >/dev/null 2>tests/object.err || true
rm -f tests/object.out tests/object.err
for program in tests/array-negative.hk tests/array-range.hk tests/array-fractional.hk tests/array-pop-empty.hk tests/array-invalid-method.hk tests/array-push-arity.hk; do
  if ./haklang "$program" >tests/array.out 2>tests/array.err; then echo "$program unexpectedly succeeded" >&2; exit 1; fi
done
./haklang tests/array-negative.hk >/dev/null 2>tests/array.err || true
grep -q 'array index cannot be negative' tests/array.err
./haklang tests/array-range.hk >/dev/null 2>tests/array.err || true
grep -q 'array index out of range' tests/array.err
./haklang tests/array-fractional.hk >/dev/null 2>tests/array.err || true
grep -q 'array index must be an integer' tests/array.err
./haklang tests/array-pop-empty.hk >/dev/null 2>tests/array.err || true
grep -q 'cannot pop an empty array' tests/array.err
./haklang tests/array-invalid-method.hk >/dev/null 2>tests/array.err || true
grep -q "unknown array method 'shift'" tests/array.err
./haklang tests/array-push-arity.hk >/dev/null 2>tests/array.err || true
grep -q 'push expects one argument' tests/array.err
rm -f tests/array.out tests/array.err
if ./haklang tests/max-call-depth.hk >tests/depth.out 2>tests/depth.err; then echo 'maximum-depth test unexpectedly succeeded' >&2; exit 1; fi
grep -q 'maximum function call depth (128) exceeded' tests/depth.err
rm -f tests/depth.out tests/depth.err
if ./haklang tests/give-outside.hk >tests/give.out 2>tests/give.err; then echo 'give outside function unexpectedly succeeded' >&2; exit 1; fi
grep -q 'tests/give-outside.hk:1:1: give outside function' tests/give.err
rm -f tests/give.out tests/give.err
for program in tests/function-arity.hk tests/undefined-function.hk tests/non-function.hk tests/duplicate-parameter.hk; do
  if ./haklang "$program" >tests/function.out 2>tests/function.err; then echo "$program unexpectedly succeeded" >&2; exit 1; fi
  grep -q "$program:.*:" tests/function.err
done
./haklang tests/function-arity.hk >/dev/null 2>tests/function.err || true
grep -q "expects 1 argument(s), got 0" tests/function.err
./haklang tests/undefined-function.hk >/dev/null 2>tests/function.err || true
grep -q "undefined function 'missing'" tests/function.err
./haklang tests/non-function.hk >/dev/null 2>tests/function.err || true
grep -q "'x' is not a function" tests/function.err
./haklang tests/duplicate-parameter.hk >/dev/null 2>tests/function.err || true
grep -q "duplicate parameter 'a'" tests/function.err
rm -f tests/function.out tests/function.err
if ./haklang tests/invalid-loop.hk >tests/invalid.out 2>tests/invalid.err; then echo 'invalid loop unexpectedly succeeded' >&2; exit 1; fi
grep -q 'tests/invalid-loop.hk:1:' tests/invalid.err
rm -f tests/invalid.out tests/invalid.err
echo 'All HakLang tests passed.'
