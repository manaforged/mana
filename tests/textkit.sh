#!/bin/sh
set -eu
mana_repo=$1
mana_url=https://github.com/manaforged/textkit.git
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
rm -rf "$mana_repo"
mkdir -p "$mana_repo"
for mana_file in mana.toml README.md LICENSE .gitignore src tests; do
    cp -R "$mana_root/apps/textkit/$mana_file" "$mana_repo/$mana_file"
done
cd "$mana_repo"
git init -q -b main
git add -A
GIT_AUTHOR_DATE=2026-10-01T00:00:00Z GIT_COMMITTER_DATE=2026-10-01T00:00:00Z \
    git -c user.name="Thomas Gardiner" -c user.email=thomas@manaforge.tech \
    -c commit.gpgsign=false commit -qm "textkit: add word, slug, wrap, and title helpers"
echo "GIT_CONFIG_COUNT=1"
echo "GIT_CONFIG_KEY_0=url.$mana_repo.insteadOf"
echo "GIT_CONFIG_VALUE_0=$mana_url"
echo "TEXTKIT_COMMIT=$(git rev-parse HEAD)"
