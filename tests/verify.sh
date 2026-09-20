#!/bin/sh
set -eu
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
export MANA_HOME="$mana_root"
cd "$mana_root"
mana_output="$mana_root/.mana/verify"
mkdir -p "$mana_output"
./mana check-style
./mana bootstrap
./mana build mana.mana -o "$mana_output/stage2"
"$mana_output/stage2" build mana.mana -o "$mana_output/stage3"
"$mana_output/stage3" emit mana.mana -o "$mana_output/stage4"
cmp "$mana_output/stage2.cpp" "$mana_output/stage3.cpp"
cmp "$mana_output/stage3.cpp" "$mana_output/stage4.cpp"
cmp bootstrap/mana.cpp "$mana_output/stage4.cpp"
echo "compiler fixpoint and snapshot match"
"$mana_output/stage3" run examples/hello.mana
"$mana_output/stage3" run examples/stdlib.mana
sh tests/run.sh "$mana_output/stage3"
echo "verification passed"
