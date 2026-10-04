#!/bin/sh
set -eu
mana_compiler=$1
mana_dir=$2
mana_guard=/usr/lib/libgmalloc.dylib
if [ ! -f "$mana_guard" ]; then
    echo "skipped: guarded allocation checks need macOS Guard Malloc"
    exit 0
fi
rm -rf "$mana_dir"
mkdir -p "$mana_dir"
for mana_case in view_of_element_argument derive_without_trait_import view_text_ownership; do
    "$mana_compiler" build "tests/accept/$mana_case.mana" -o "$mana_dir/$mana_case" > /dev/null
    mana_out="$mana_dir/$mana_case.out"
    if ! DYLD_INSERT_LIBRARIES="$mana_guard" "$mana_dir/$mana_case" > "$mana_out" 2>&1; then
        echo "fail: $mana_case touched freed or foreign memory under Guard Malloc"
        exit 1
    fi
done
echo "pass: guarded allocation checks"
