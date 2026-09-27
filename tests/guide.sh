#!/bin/sh
set -eu
mana_compiler=$1
mana_guide=$2
rm -rf "$mana_guide"
mkdir -p "$mana_guide"
awk -v dir="$mana_guide" '
    /^```mana$/ { count += 1; name = FILENAME; sub(/.*\//, "", name); sub(/\.md$/, "", name)
        file = dir "/" name "-" count ".mana"; inside = 1; next }
    /^```$/ { inside = 0; next }
    inside { print > file }
' docs/guide/*.md
for mana_block in "$mana_guide"/*.mana; do
    "$mana_compiler" check "$mana_block" > "$mana_guide.log" 2>&1 \
        || { echo "fail: $mana_block"; cat "$mana_guide.log"; exit 1; }
done
echo "pass: guide programs"
