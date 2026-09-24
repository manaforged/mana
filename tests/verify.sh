#!/bin/sh
set -eu
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
export MANA_HOME="$mana_root"
cd "$mana_root"
mana_output="$mana_root/.mana/verify"
mkdir -p "$mana_output"
mana_os=$(uname -s | tr '[:upper:]' '[:lower:]')
mana_arch=$(uname -m)
./mana check-style
./mana bootstrap
./mana emit mana.mana -o "$mana_output/stage4"
cmp "bootstrap/mana-$mana_os-$mana_arch.s" "$mana_output/stage4.s"
echo "compiler fixpoint and snapshot match"
./mana build mana.mana -o "$mana_output/stage2"
"$mana_output/stage2" build mana.mana -o "$mana_output/stage3"
cmp "$mana_output/stage2.s" "$mana_output/stage3.s"
echo "native stage fixpoint match"
for mana_example in examples/*.mana; do
    mana_name=$(basename "$mana_example" .mana)
    "$mana_output/stage2" build "$mana_example" -o "$mana_output/$mana_name"
    if test -f "examples/$mana_name.out"; then
        if test -f "examples/data/$mana_name.txt"; then
            "$mana_output/$mana_name" "examples/data/$mana_name.txt" \
                > "$mana_output/$mana_name.example.out"
        else
            "$mana_output/$mana_name" > "$mana_output/$mana_name.example.out"
        fi
        cmp "examples/$mana_name.out" "$mana_output/$mana_name.example.out"
    fi
    echo "pass: examples/$mana_name"
done
for mana_app in apps/*/mana.toml; do
    mana_app_dir=$(dirname "$mana_app")
    (cd "$mana_app_dir" && "$mana_output/stage2" check > /dev/null)
    echo "pass: $mana_app_dir"
done
"$mana_output/stage2" test --repeat
"$mana_output/stage2" test --self
echo "verification passed"
