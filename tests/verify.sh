#!/bin/sh
set -eu
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
. "$mana_root/tests/host.sh"
export MANA_HOME="$mana_root"
cd "$mana_root"
mana_output="$mana_root/.mana/verify"
mkdir -p "$mana_output"
mana_require_snapshot
./mana check-style
sh tests/style.sh "$mana_output/style"
./mana bootstrap
find compiler std apps examples bench -name '*.mana' -type f ! -path '*/.mana/*' \
    | sort | xargs ./mana fmt --check mana.mana
echo "formatting matches mana fmt"
./mana emit mana.mana -o "$mana_output/stage4"
cmp "$mana_snapshot" "$mana_output/stage4.s"
echo "compiler fixpoint and snapshot match"
for mana_pair in darwin-arm64:arm64-apple-macos linux-x86_64:x86_64-linux-gnu; do
    mana_other="bootstrap/mana-${mana_pair%%:*}.s"
    if test "${mana_pair%%:*}" != "$mana_host" && command -v clang > /dev/null; then
        clang -target "${mana_pair#*:}" -c "$mana_other" -o "$mana_output/snapshot.o"
        echo "pass: assemble $mana_other"
    fi
done
./mana build mana.mana -o "$mana_output/stage2"
"$mana_output/stage2" build mana.mana -o "$mana_output/stage3"
cmp "$mana_output/stage2" "$mana_output/stage3"
echo "native stage fixpoint match"
if test "$mana_host" = linux-x86_64 && command -v as > /dev/null \
    && command -v objcopy > /dev/null; then
    as --64 -o "$mana_output/gas.o" "$mana_output/stage4.s"
    "$mana_output/stage2" emit --object mana.mana -o "$mana_output/own"
    objcopy -O binary -j .text "$mana_output/gas.o" "$mana_output/gas.text"
    objcopy -O binary -j .text "$mana_output/own.o" "$mana_output/own.text"
    cmp "$mana_output/gas.text" "$mana_output/own.text"
    echo "pass: owned assembler matches as"
fi
mana_dist="$mana_output/dist"
rm -rf "$mana_dist"
mkdir -p "$mana_dist/archive" "$mana_dist/elsewhere"
cp "$mana_output/stage2" "$mana_dist/archive/mana"
cp -R std "$mana_dist/archive/std"
cp examples/hello.mana "$mana_dist/elsewhere/hello.mana"
(cd "$mana_dist/elsewhere" \
    && env -i HOME="$HOME" PATH=/nonexistent ../archive/mana run hello.mana) \
    > "$mana_dist/hello.txt"
cmp "$mana_dist/hello.txt" examples/hello.out
echo "pass: unpacked archive runs with an empty PATH"
cp "$mana_output/stage2" "$mana_dist/elsewhere/mana"
if (cd "$mana_dist/elsewhere" && env -i PATH=/nonexistent ./mana run hello.mana) \
    2> "$mana_dist/nostd.txt"; then
    echo "fail: a compiler with no std next to it ran hello.mana"
    exit 1
fi
grep -q "cannot find the standard library" "$mana_dist/nostd.txt"
echo "pass: a missing std names its directory"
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
for mana_bench in bench/*.mana; do
    mana_name=$(basename "$mana_bench" .mana)
    "$mana_output/stage2" build "$mana_bench" -o "$mana_output/bench-$mana_name"
    echo "pass: bench/$mana_name"
done
find std -type d -path 'std/os/*' -prune -o -type f -name '*.mana' ! -name prelude.mana \
    -print | sort > "$mana_output/std.txt"
{
    while read -r mana_std; do
        if ! test -f "$(dirname "$mana_std").mana"; then
            mana_module=${mana_std#std/}
            mana_module=$(echo "${mana_module%.mana}" | tr / .)
            echo "import $mana_module as std_$(echo "$mana_module" | tr . _);"
        fi
    done < "$mana_output/std.txt"
    echo "fn main() {}"
} > "$mana_output/std_all.mana"
for mana_target in linux macos windows; do
    "$mana_output/stage2" check --target "$mana_target" "$mana_output/std_all.mana" \
        > "$mana_output/std_all.log" 2>&1 || { cat "$mana_output/std_all.log"; exit 1; }
done
echo "pass: std modules"
"$mana_output/stage2" doc --check -o "$mana_output/doc" > "$mana_output/doc.log" 2>&1 \
    || { cat "$mana_output/doc.log"; exit 1; }
echo "pass: std reference examples"
sh tests/doc.sh "$mana_output/stage2" "$mana_output/docfix"
sh tests/inspect.sh "$mana_output/stage2" "$mana_output/inspect"
sh tests/tls12.sh "$mana_output/stage2" "$mana_output/tls12"
sh tests/memory.sh "$mana_output/stage2" "$mana_output/memory"
sh tests/guide.sh "$mana_output/stage2" "$mana_output/guide"
for mana_app in apps/*/mana.toml; do
    mana_app_dir=$(dirname "$mana_app")
    rm -rf "$mana_app_dir/.mana/deps"
    (cd "$mana_app_dir" && "$mana_output/stage2" check > /dev/null \
        && "$mana_output/stage2" test > "$mana_output/app.log" 2>&1) \
        || { cat "$mana_output/app.log"; echo "fail: $mana_app_dir"; exit 1; }
    echo "pass: $mana_app_dir"
done
mana_pkg="$mana_output/packages"
rm -rf "$mana_pkg"
mkdir -p "$mana_pkg/lib/src" "$mana_pkg/app/src"
printf '[package]\nname = "greet"\nversion = "0.1.0"\nentry = "src/greet.mana"\n' \
    > "$mana_pkg/lib/mana.toml"
printf 'pub fn hello() -> str {\n    return "first";\n}\n' > "$mana_pkg/lib/src/greet.mana"
mana_git() {
    git -C "$mana_pkg/lib" -c user.email=verify@localhost -c user.name=verify "$@" > /dev/null
}
mana_git init -q
mana_git add -A
mana_git commit -qm first
printf '[package]\nname = "app"\nversion = "0.1.0"\nentry = "src/main.mana"\n' \
    > "$mana_pkg/app/mana.toml"
printf 'import greet;\n\nfn main() {\n    print(greet.hello());\n}\n' \
    > "$mana_pkg/app/src/main.mana"
(cd "$mana_pkg/app" && "$mana_output/stage2" add "$mana_pkg/lib" --name greet > /dev/null)
printf 'pub fn hello() -> str {\n    return "second";\n}\n' > "$mana_pkg/lib/src/greet.mana"
mana_git commit -qam second
rm -rf "$mana_pkg/app/.mana/deps"
mana_pinned=$(cd "$mana_pkg/app" && "$mana_output/stage2" run 2> /dev/null)
if [ "$mana_pinned" != "first" ]; then
    echo "fail: mana.lock did not pin the first commit, got '$mana_pinned'"
    exit 1
fi
echo "pass: git dependencies resolve through mana.lock"
mkdir -p "$mana_pkg/named/src"
printf '[package]\nname = "named"\nversion = "0.1.0"\nentry = "src/main.mana"\n' \
    > "$mana_pkg/named/mana.toml"
cp "$mana_pkg/app/src/main.mana" "$mana_pkg/named/src/main.mana"
(cd "$mana_pkg/named" && "$mana_output/stage2" add "$mana_pkg/lib" > /dev/null)
if ! grep -q '^greet = ' "$mana_pkg/named/mana.toml"; then
    echo "fail: mana add did not name the dependency after its manifest"
    cat "$mana_pkg/named/mana.toml"
    exit 1
fi
echo "pass: mana add names a dependency after its manifest"
mana_proj="$mana_output/project"
rm -rf "$mana_proj"
mkdir -p "$mana_proj"
(cd "$mana_proj" && "$mana_output/stage2" init shapes --lib > /dev/null)
mana_lib="$mana_proj/shapes"
cat > "$mana_lib/src/square.mana" <<'MANA'
pub const SIDES: int = 4;

pub fn area(side: int) -> int {
    return side * SIDES;
}
MANA
(cd "$mana_lib" && "$mana_output/stage2" check > /dev/null)
"$mana_output/stage2" check "$mana_lib/src/square.mana" > /dev/null
if (cd "$mana_lib" && "$mana_output/stage2" build > /dev/null 2>&1); then
    echo "fail: a library built as a program"
    exit 1
fi
cat > "$mana_lib/tests/accept/area.mana" <<'MANA'
import fs;
import square;

@effects(fs)
fn main() {
    print(square.area(square.SIDES));
    print(fs.is_file("mana.toml"));
}
MANA
if (cd "$mana_lib/src" && "$mana_output/stage2" test > "$mana_proj/orphan.txt"); then
    echo "fail: a case with no .expect passed"
    exit 1
fi
grep -q "area.mana: no .expect file" "$mana_proj/orphan.txt"
(cd "$mana_lib/src" && "$mana_output/stage2" test --bless > /dev/null) || true
(cd "$mana_lib/src" && "$mana_output/stage2" test > /dev/null)
grep -q "^16$" "$mana_lib/tests/accept/area.expect"
grep -q "^true$" "$mana_lib/tests/accept/area.expect"
echo "pass: library projects, new cases, and the case working directory"
"$mana_output/stage2" test --self
"$mana_output/stage2" test --repeat
echo "verification passed"
