#!/bin/bash
# Checks out the parts that patches/<project>/sparse lists of a submodule that only records a commit, as most of it is
# not needed: fetch.sh <directory>. It goes to /build/fetch. Runs in the container.
set -euo pipefail

name=$(basename "$1")
sparse=/canopy/patches/$name/sparse
dir=/build/fetch/$name
commit=$(git -c safe.directory=/canopy -C /canopy rev-parse ":upstream/$1")
version="$commit $(sha256sum < $sparse)"
[ "$(cat $dir/.git/version 2> /dev/null)" != "$version" ] || exit 0

rm -rf $dir
git init -q $dir
cd $dir
git remote add origin "$(git config -f /canopy/.gitmodules "submodule.upstream/$1.url")"
git sparse-checkout set --no-cone --stdin < $sparse
git fetch -q --depth 1 --filter=blob:none origin "$commit"
git checkout -q FETCH_HEAD
echo "$version" > .git/version
