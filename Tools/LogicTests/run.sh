#!/bin/sh
# Compiles the engine-free game rules against the stand-in for Unreal's CoreMinimal.h that Tests/LogicChecks uses, and runs them.
# Needs only g++. Unreal itself is not needed, so this runs on any Linux machine or in CI.
set -e
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../Source/LastStopMotel"
out=$(mktemp -d)
fail=0
for t in "$here"/*Tests.cpp; do
  name=$(basename "$t" .cpp)
  g++ -std=c++20 -Wall -Wshadow -I"$here/../../Tests/LogicChecks/Stubs" -I"$src" "$t" -o "$out/$name"
  # A failing suite fails the whole run; passing lines are left out of the output.
  "$out/$name" > "$out/$name.log" || fail=1
  grep -v '^pass' "$out/$name.log" || true
done
exit $fail
