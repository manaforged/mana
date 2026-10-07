#!/bin/sh
set -eu
mana_compiler=$1
mana_fixture=$2
rm -rf "$mana_fixture"
mkdir -p "$mana_fixture/examples"
cp -R std "$mana_fixture/std"
cp -R examples/std "$mana_fixture/examples/std"
mana_doc() {
    MANA_HOME="$mana_fixture" "$mana_compiler" doc -o "$mana_fixture/pages" "$@" \
        > "$mana_fixture/doc.log" 2>&1
}
mana_has() {
    if ! grep -q -- "$1" "$mana_fixture/doc.log"; then
        echo "fail: mana doc output lacks '$1'"
        cat "$mana_fixture/doc.log"
        exit 1
    fi
}
mana_lacks() {
    if grep -q -- "$1" "$mana_fixture/doc.log"; then
        echo "fail: mana doc output has '$1'"
        cat "$mana_fixture/doc.log"
        exit 1
    fi
}
cat >> "$mana_fixture/std/fs.mana" << 'EOF'

pub fn fixture_used() -> int {
    return 1;
}

pub fn fixture_unused() -> bool {
    return true;
}
EOF
cat >> "$mana_fixture/examples/std/fs_examples.mana" << 'EOF'

example fixture_used for fs.fixture_used {
    print(fs.fixture_used());
}

example fixture_unused for fs.fixture_unused {
    print(fs.fixture_unused());
}
EOF
printf 'fn main() {}\n' > "$mana_fixture/empty.mana"
printf 'import fs;\n\nfn main() {\n    print(fs.fixture_used());\n}\n' \
    > "$mana_fixture/caller.mana"
mana_doc --callers "$mana_fixture/empty.mana" || { cat "$mana_fixture/doc.log"; exit 1; }
mana_has "warn: uncalled: fs.fixture_used has no caller"
mana_has "warn: uncalled: fs.fixture_unused has no caller"
mana_has "surface: "
mana_doc --callers "$mana_fixture/caller.mana" || { cat "$mana_fixture/doc.log"; exit 1; }
mana_lacks "uncalled: fs.fixture_used "
mana_has "warn: uncalled: fs.fixture_unused has no caller"
if ! grep -q '^- `fs.fixture_used`: `pub fn fixture_used() -> int`$' \
    "$mana_fixture/api/std.md"; then
    echo "fail: mana doc did not write fs.fixture_used to api/std.md"
    exit 1
fi
mana_doc --check || { cat "$mana_fixture/doc.log"; exit 1; }
printf '\npub fn fixture_late() -> int {\n    return 2;\n}\n' >> "$mana_fixture/std/fs.mana"
printf '\nexample fixture_late for fs.fixture_late {\n    print(fs.fixture_late());\n}\n' \
    >> "$mana_fixture/examples/std/fs_examples.mana"
if mana_doc --check; then
    echo "fail: mana doc --check passed with a stale api/std.md"
    cat "$mana_fixture/doc.log"
    exit 1
fi
mana_has "api/std.md is stale"
mana_has '+ - `fs.fixture_late`: `pub fn fixture_late() -> int`'
cat >> "$mana_fixture/std/fs.mana" << 'EOF'

@effects(fs)
pub fn read_text(path: str) -> str ! IOError {
    return read_str(path)?;
}
EOF
cat >> "$mana_fixture/std/path.mana" << 'EOF'

impl char {
    pub fn fixture_code(self) -> int {
        return self.code();
    }
}
EOF
cat >> "$mana_fixture/examples/std/fs_examples.mana" << 'EOF'

@effects(fs)
example read_text for fs.read_text ! IOError {
    print(fs.read_text("notes.txt")?);
}
EOF
cat >> "$mana_fixture/examples/std/path_examples.mana" << 'EOF'

example fixture_code for char.fixture_code {
    print('a'.fixture_code());
}
EOF
mana_doc || { cat "$mana_fixture/doc.log"; exit 1; }
if mana_doc --check; then
    echo "fail: mana doc --check passed with a forwarder and a split owner"
    cat "$mana_fixture/doc.log"
    exit 1
fi
mana_has "deny: forwarder: fs.read_text only calls fs.read_str with its own parameters"
mana_has "deny: split-owner: char methods are declared in char, path"
mana_has "note: same-signature: fs.read_str, fs.read_text share (read str) -> str ! IOError"
mana_lacks "api/std.md is stale"
echo "pass: std reference lints and api/std.md"
