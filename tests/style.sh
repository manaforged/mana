#!/bin/sh
set -eu
mana_style=$1
rm -rf "$mana_style"
mkdir -p "$mana_style"/compiler "$mana_style"/std "$mana_style"/apps "$mana_style"/bench \
    "$mana_style"/examples/std "$mana_style"/tests/accept "$mana_style"/docs/guide
cp mana "$mana_style/mana"
cp tests/host.sh tests/jargon.txt "$mana_style/tests/"
touch "$mana_style/mana.mana" "$mana_style/README.md" "$mana_style/docs/guide/start.md" \
    "$mana_style/compiler/probe.mana" "$mana_style/std/probe.mana" \
    "$mana_style/apps/probe.mana" "$mana_style/bench/probe.mana" \
    "$mana_style/examples/probe.mana" "$mana_style/examples/std/probe.mana" \
    "$mana_style/tests/accept/probe.mana"
cat > "$mana_style/compiler/probe.mana" <<'MANA'
fn main() {
    let authority = "authority";
    let field = "\"authority\":";
    let message = "cannot change this value; declare it with var";
}
MANA
sh "$mana_style/mana" check-style
for mana_phrase in '"cannot grant WRITE"' '"WRITE" + " is required"'; do
    printf 'fn main() {\n    let message = %s;\n}\n' "$mana_phrase" \
        > "$mana_style/compiler/probe.mana"
    if sh "$mana_style/mana" check-style > "$mana_style/result"; then
        echo "fail: check-style accepted a compiler term in a message"
        exit 1
    fi
    grep -Fq 'compiler/probe.mana:2: compiler term in reader text: WRITE' "$mana_style/result"
done
: > "$mana_style/compiler/probe.mana"
for mana_page in README.md docs/guide/start.md; do
    printf 'A loan keeps the value alive.\n' > "$mana_style/$mana_page"
    if sh "$mana_style/mana" check-style > "$mana_style/result"; then
        echo "fail: check-style accepted a compiler term in $mana_page"
        exit 1
    fi
    grep -Fq "$mana_page:1: compiler term in reader text: loans?" "$mana_style/result"
    : > "$mana_style/$mana_page"
done
echo "pass: plain wording in messages and guide"
