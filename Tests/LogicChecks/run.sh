#!/usr/bin/env bash
# Cloud logic checks for Last Stop Motel.
#
# Unreal can't run on GitHub's machines, so this compiles the game's engine-free code
# (the headers under Source/LastStopMotel that need nothing but CoreMinimal.h) with a plain
# C++ compiler against the stand-in types in Stubs/, then runs LogicChecks.cpp.
# The full playtest still runs on the PC: "Play Demo.cmd" -check.
#
# Usage: Tests/LogicChecks/run.sh   (needs g++ or clang++; set CXX to choose)
#        Tests/LogicChecks/run.sh --voice-lines   lists every spoken line, for Tools/Voices/record.py
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
SRC="$ROOT/Source/LastStopMotel"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
CXX="${CXX:-g++}"
FLAGS=(-std=c++20 -I"$HERE/Stubs" -I"$SRC" -I"$OUT" "-DMOTEL_VOICES=\"$ROOT/Content/Voices\"")

# 1. Find the engine-free headers: every include is CoreMinimal.h or another engine-free header.
declare -A logic=()
changed=1
while [ "$changed" = 1 ]; do
    changed=0
    for header in "$SRC"/*.h; do
        name="$(basename "$header")"
        [ -n "${logic[$name]:-}" ] && continue
        ok=1
        while IFS= read -r inc; do
            [ "$inc" = "CoreMinimal.h" ] && continue
            if [ -z "${logic[$inc]:-}" ]; then ok=0; break; fi
        done < <(sed -n 's/^[[:space:]]*#include[[:space:]]*"\([^"]*\)".*/\1/p' "$header" | tr -d '\r')
        if [ "$ok" = 1 ]; then logic[$name]=1; changed=1; fi
    done
done
echo "Engine-free headers: $(printf '%s ' "${!logic[@]}" | tr ' ' '\n' | sort | tr '\n' ' ')"

# 2. Each of them must compile on its own, so new game logic stays testable in the cloud.
for name in $(printf '%s\n' "${!logic[@]}" | sort); do
    [ "${1:-}" = --voice-lines ] && break
    printf '#include "%s"\n#include "%s"\nint main() { return 0; }\n' "$name" "$name" > "$OUT/one.cpp"
    "$CXX" "${FLAGS[@]}" -fsyntax-only "$OUT/one.cpp" || { echo "FAIL: $name does not compile on its own"; exit 1; }
done
echo "Each engine-free header compiles on its own."

# 3. The guest list lives in Reception.cpp next to engine code, so copy just that table out.
awk '/^const FTraveler& FReception::Profile\(/ { on=1 } on { print } on && /^}/ { exit }' \
    "$SRC/Reception.cpp" | tr -d '\r' > "$OUT/GuestProfiles.inl"
grep -q 'return Guests' "$OUT/GuestProfiles.inl" || { echo "FAIL: could not find FReception::Profile in Reception.cpp"; exit 1; }

# 4. Build the checks with memory and undefined-behaviour guards, then run them.
SANITIZE=(-fsanitize=address,undefined -fno-sanitize-recover=all)
[ "${1:-}" = --voice-lines ] && SANITIZE=(-O0)
"$CXX" "${FLAGS[@]}" -O1 -g -Wall -Wextra -Wno-unused-parameter "${SANITIZE[@]}" \
    "$HERE/LogicChecks.cpp" -o "$OUT/logic-checks"
"$OUT/logic-checks" "$@"
