#!/bin/sh
set -eu
bin=${1:-./haklang-alloc-test}
error_file=tests/repl-alloc.err
: >"$error_file"

if printf 'show 1\n' | HAKLANG_TEST_ALLOC_AFTER=0 "$bin" >/dev/null 2>>"$error_file"; then
    echo 'REPL line allocation failure unexpectedly succeeded' >&2
    rm -f "$error_file"
    exit 1
else
    status=$?
    [ "$status" -eq 1 ] || { echo "unexpected REPL status $status" >&2; exit 1; }
fi
grep -q 'out of memory reading input line' "$error_file"

if printf 'show 1\n' | HAKLANG_TEST_ALLOC_AFTER=1 "$bin" >/dev/null 2>>"$error_file"; then
    echo 'REPL command buffer allocation failure unexpectedly succeeded' >&2
    rm -f "$error_file"
    exit 1
else
    status=$?
    [ "$status" -eq 1 ] || { echo "unexpected REPL status $status" >&2; exit 1; }
fi
grep -q 'out of memory reading command' "$error_file"

if HAKLANG_TEST_ALLOC_AFTER=0 "$bin" examples/hello.hk >/dev/null 2>>"$error_file"; then
    echo 'source file allocation failure unexpectedly succeeded' >&2
    rm -f "$error_file"
    exit 1
else
    status=$?
    [ "$status" -eq 1 ] || { echo "unexpected file-reader status $status" >&2; exit 1; }
fi
grep -q 'out of memory reading source file' "$error_file"

failure=0
while [ "$failure" -lt 64 ]; do
    input='create id(value) {
 give value
}
show id(2)
:quit
'
    if printf '%b' "$input" | HAKLANG_TEST_ALLOC_AFTER="$failure" "$bin" >/dev/null 2>>"$error_file"; then
        :
    else
        status=$?
        if [ "$status" -ne 1 ]; then
            echo "REPL allocation sweep exited with status $status" >&2
            rm -f "$error_file"
            exit 1
        fi
    fi
    failure=$((failure + 1))
done
grep -q 'out of memory retaining function AST' "$error_file"

failure=0
while [ "$failure" -lt 64 ]; do
    if awk 'BEGIN { for (i = 0; i < 6000; i++) printf "x"; print "" }' |
       HAKLANG_TEST_ALLOC_AFTER="$failure" "$bin" tests/ask-length.hk >/dev/null 2>>"$error_file"; then
        :
    else
        status=$?
        if [ "$status" -ne 1 ]; then
            echo "input allocation sweep exited with status $status" >&2
            rm -f "$error_file"
            exit 1
        fi
    fi
    failure=$((failure + 1))
done
grep -q 'could not allocate input buffer' "$error_file"
rm -f "$error_file"
echo 'REPL allocation failure tests passed.'
