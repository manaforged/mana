#!/bin/sh
set -eu
mana_compiler=$1
mana_dir=$2
mana_limit=30
rm -rf "$mana_dir"
mkdir -p "$mana_dir"
printf 'import fs;\n\n@effects(fs)\nfn main() {\n    print(fs.exists("notes.txt") ?? false);\n}\n' \
    > "$mana_dir/probe.mana"
"$mana_compiler" inspect "$mana_dir/probe.mana" --json > "$mana_dir/probe.json" 2>&1 &
mana_pid=$!
mana_waited=0
while kill -0 "$mana_pid" 2> /dev/null; do
    if [ "$mana_waited" -ge "$mana_limit" ]; then
        kill "$mana_pid" 2> /dev/null || true
        echo "fail: mana inspect --json took more than $mana_limit seconds"
        exit 1
    fi
    sleep 1
    mana_waited=$((mana_waited + 1))
done
wait "$mana_pid" || { cat "$mana_dir/probe.json"; exit 1; }
if ! grep -q '"checked_functions"' "$mana_dir/probe.json"; then
    echo "fail: mana inspect --json wrote no checked program"
    exit 1
fi
echo "pass: mana inspect --json on a program that imports fs"
