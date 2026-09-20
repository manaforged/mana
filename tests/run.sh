#!/bin/sh
set -eu
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
export MANA_HOME="$mana_root"
mana_compiler=${1:-$mana_root/.mana/build/mana}
mana_output="$mana_root/.mana/tests"
mkdir -p "$mana_output"
mana_count=0
for mana_expected in "$mana_root"/tests/accept/*.out; do
    mana_source=${mana_expected%.out}.mana
    mana_name=$(basename "$mana_source" .mana)
    "$mana_compiler" build "$mana_source" -o "$mana_output/$mana_name" \
        > "$mana_output/$mana_name.build.log" 2>&1 || {
        cat "$mana_output/$mana_name.build.log" >&2
        exit 1
    }
    "$mana_output/$mana_name" > "$mana_output/$mana_name.out" \
        2> "$mana_output/$mana_name.err" || {
        cat "$mana_output/$mana_name.err" >&2
        exit 1
    }
    cmp "$mana_expected" "$mana_output/$mana_name.out"
    test ! -s "$mana_output/$mana_name.err"
    echo "pass: $mana_name"
    mana_count=$((mana_count + 1))
done
for mana_expected in "$mana_root"/tests/reject/*.err; do
    mana_source=${mana_expected%.err}.mana
    mana_name=$(basename "$mana_source" .mana)
    if "$mana_compiler" check "$mana_source" > "$mana_output/$mana_name.log" 2>&1; then
        echo "expected rejection: $mana_name" >&2
        exit 1
    else
        mana_result=$?
        test "$mana_result" -eq 1
    fi
    grep -F -f "$mana_expected" "$mana_output/$mana_name.log" > /dev/null || {
        cat "$mana_output/$mana_name.log" >&2
        exit 1
    }
    echo "pass: $mana_name"
    mana_count=$((mana_count + 1))
done
for mana_expected in "$mana_root"/tests/runtime/*.err; do
    mana_source=${mana_expected%.err}.mana
    mana_name=$(basename "$mana_source" .mana)
    "$mana_compiler" build "$mana_source" -o "$mana_output/$mana_name" \
        > "$mana_output/$mana_name.build.log" 2>&1 || {
        cat "$mana_output/$mana_name.build.log" >&2
        exit 1
    }
    if "$mana_output/$mana_name" > "$mana_output/$mana_name.log" 2>&1; then
        echo "expected runtime failure: $mana_name" >&2
        exit 1
    else
        mana_result=$?
        test "$mana_result" -eq 1
    fi
    grep -F -f "$mana_expected" "$mana_output/$mana_name.log" > /dev/null || {
        cat "$mana_output/$mana_name.log" >&2
        exit 1
    }
    echo "pass: $mana_name"
    mana_count=$((mana_count + 1))
done
echo "$mana_count conformance cases passed"
