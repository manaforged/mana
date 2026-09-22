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
./mana build examples/hello.mana -o "$mana_output/hello"
"$mana_output/hello"
./mana build mana.mana -o "$mana_output/stage2"
"$mana_output/stage2" build mana.mana -o "$mana_output/stage3"
cmp "$mana_output/stage2.s" "$mana_output/stage3.s"
echo "native stage fixpoint match"
"$mana_output/stage2" run examples/stdlib.mana
sh tests/run.sh "$mana_output/stage2"
echo "verification passed"
