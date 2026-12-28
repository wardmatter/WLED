#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
repo=$(git rev-parse --show-toplevel)
base=$(cat upstream.sha)
[[ $base =~ ^[a-f0-9]{40}$ ]]
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git init -q "$work"
cd "$work"
git fetch --depth=1 https://github.com/wled/WLED.git "$(cat "$root/upstream.sha")"
git checkout --detach FETCH_HEAD
test "$(git rev-parse HEAD)" = "$(cat "$root/upstream.sha")"
git -C "$repo" fetch --no-tags --depth=1 "$work" "$base"
git -C "$repo" diff --binary "$base" HEAD -- . ':!tools/corematrix/firmware' > "$work/board.patch"
git apply --check board.patch
git apply board.patch
for test in frame bus; do
  c++ -std=c++17 -Wall -Wextra -Werror "tools/corematrix/test_$test.cpp" -o "$work/test_$test"
  "$work/test_$test"
done
npm ci
npm test
npm run build
pio run -e corematrix
python3 "$root/verify.py" .pio/build/corematrix "$root/dist"
