#!/bin/sh
set -eu
mana_root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
export MANA_HOME="$mana_root"
cd "$mana_root"
if [ "$#" -lt 1 ]; then
    echo "usage: sh tests/gate.sh <base> [jobs] [native-receipt...]" >&2
    exit 2
fi
gate_base=$1
shift
if [ "$#" -gt 0 ]; then
    gate_jobs=$1
    shift
else
    gate_jobs=$(getconf _NPROCESSORS_ONLN)
fi
gate_dir="$mana_root/.mana/gate"
gate_status=0
mkdir -p "$gate_dir"

echo "gate: verify"
./mana verify > "$gate_dir/verify.log" 2>&1 || {
    tail -20 "$gate_dir/verify.log"
    echo "gate: verify failed"
    exit 1
}
cp .mana/test/digests.txt "$gate_dir/digests.txt"
echo "gate: digests in .mana/gate/digests.txt; compare targets with mana test --compare"

echo "gate: fail-first"
gate_cases=$(git diff --name-only --diff-filter=AM "$gate_base" -- tests \
    | sed -E -n 's#^tests/([a-z]+)/([a-z0-9_]+)\.(mana|expect)$#\1/\2#p' \
    | grep -v '^engine/' | grep -v '_support$' | sort -u || true)
if git log --format=%s "$gate_base"..HEAD | grep -Eq '(^fix|^[^:]+: fix )'; then
    if [ -z "$gate_cases" ]; then
        echo "gate: the range fixes a bug but adds or changes no case"
        gate_status=1
    else
        rm -rf "$gate_dir/base"
        mkdir -p "$gate_dir/base"
        git archive "$gate_base" | tar -x -C "$gate_dir/base"
        (cd "$gate_dir/base" && ./mana bootstrap > /dev/null)
        ./mana test --with "$gate_dir/base/.mana/build/mana" --expect-fail $gate_cases \
            > "$gate_dir/fail-first.log" 2>&1 || true
        gate_total=$(echo "$gate_cases" | wc -w)
        gate_passing=$(grep -c '^passes at base' "$gate_dir/fail-first.log" || true)
        grep '^passes at base' "$gate_dir/fail-first.log" || true
        if [ "$gate_passing" -lt "$gate_total" ]; then
            echo "gate: $((gate_total - gate_passing)) of $gate_total changed cases fail at base"
        else
            echo "gate: no changed case fails at $gate_base"
            gate_status=1
        fi
    fi
else
    echo "gate: no fix commits in range"
fi

echo "gate: mutation"
gate_targets=$(git diff -U0 "$gate_base" -- compiler std \
    | awk 'index($0, "+++ b") == 1 { file = substr($0, 7) }
        index($0, "@@") == 1 && file ~ /\.mana$/ {
            split($3, part, ",")
            start = substr(part[1], 2)
            count = (part[2] == "") ? 1 : part[2]
            if (count > 0) { print "--prove " file ":" start "-" start + count - 1 }
        }')
if [ -n "$gate_targets" ]; then
    gate_mutation=0
    if [ "$#" -gt 0 ]; then
        gate_count=$#
        while [ "$gate_count" -gt 0 ]; do
            gate_receipt=$1
            shift
            set -- "$@" --merge-proof "$gate_receipt"
            gate_count=$((gate_count - 1))
        done
        ./mana test $gate_targets "$@" > "$gate_dir/mutation.log" 2>&1 \
            || gate_mutation=$?
    else
        ./mana test --jobs "$gate_jobs" $gate_targets > "$gate_dir/mutation.log" 2>&1 \
            || gate_mutation=$?
        rm -f "$gate_dir/mutations.json"
        if [ -s .mana/test/mutations.json ]; then
            cp .mana/test/mutations.json "$gate_dir/mutations.json"
        else
            echo "gate: no complete native mutation receipt"
            gate_status=1
        fi
    fi
    tail -1 "$gate_dir/mutation.log"
    if [ "$gate_mutation" -ne 0 ] && ! grep -q '^survivor: ' "$gate_dir/mutation.log"; then
        echo "gate: mutation run failed"
        gate_status=1
    fi
    gate_waived=$(git log --format=%b "$gate_base"..HEAD | sed -n 's#^Survivor: ##p')
    rm -f "$gate_dir/unwaived"
    grep '^survivor: ' "$gate_dir/mutation.log" | while IFS= read -r gate_line; do
        gate_site=$(echo "$gate_line" | sed 's#^survivor: \([^:]*:[0-9]*\):.*#\1#')
        if echo "$gate_waived" | grep -qx "$gate_site"; then
            echo "gate: waived $gate_line"
        else
            echo "gate: $gate_line"
            echo x >> "$gate_dir/unwaived"
        fi
    done
    if [ -f "$gate_dir/unwaived" ]; then
        rm -f "$gate_dir/unwaived"
        gate_status=1
    fi
else
    echo "gate: no compiler or std changes"
fi

echo "gate: bless audit"
for gate_commit in $(git rev-list "$gate_base"..HEAD); do
    gate_files=$(git show --name-only --format= "$gate_commit")
    if echo "$gate_files" | grep -q '\.expect$' \
        && echo "$gate_files" | grep -q '^\(compiler\|std\)/' \
        && ! git show -s --format=%b "$gate_commit" | grep -q '^Bless: '; then
        echo "gate: $(git show -s --format='%h %s' "$gate_commit") lacks Bless:"
        gate_status=1
    fi
done

if [ "$gate_status" -ne 0 ]; then
    echo "gate: reject"
    exit 1
fi
echo "gate: clean"
