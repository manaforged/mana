#!/bin/sh
set -eu
mana_repo=$1
mana_url=https://github.com/manaforged/textkit.git
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
rm -rf "$mana_repo"
mkdir -p "$mana_repo"
cp "$mana_root/apps/textkit/mana.toml" "$mana_repo/mana.toml"
cp -R "$mana_root/apps/textkit/src" "$mana_repo/src"
cd "$mana_repo"
git init -q
git add -A
GIT_AUTHOR_DATE=2026-09-27T00:00:00Z GIT_COMMITTER_DATE=2026-09-27T00:00:00Z \
    git -c user.name=textkit -c user.email=textkit@localhost -c commit.gpgsign=false \
    commit -qm textkit
echo "GIT_CONFIG_COUNT=1"
echo "GIT_CONFIG_KEY_0=url.$mana_repo.insteadOf"
echo "GIT_CONFIG_VALUE_0=$mana_url"
echo "TEXTKIT_COMMIT=$(git rev-parse HEAD)"
