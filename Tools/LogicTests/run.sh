#!/bin/sh
# Compiles the engine-free game rules against a small stand-in for Unreal's CoreMinimal.h and runs them.
# Needs only g++. Unreal itself is not needed, so this runs on any Linux machine or in CI.
set -e
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../Source/LastStopMotel"
out=$(mktemp -d)
for t in "$here"/*Tests.cpp; do
  name=$(basename "$t" .cpp)
  g++ -std=c++20 -Wall -Wshadow -I"$here/stub" -I"$src" "$t" -o "$out/$name"
  "$out/$name" | grep -v '^pass'
done
