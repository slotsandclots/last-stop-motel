#!/bin/bash
# build.sh out : compile site sources in parallel
S=/tmp/old/Source/LastStopMotel; O=/tmp/op/obj; mkdir -p $O
ls $S/*.cpp | grep -v -E 'MotelPlayer|ShiftHUD|PlayCheck|LastStopMotel.cpp' | xargs -P4 -I{} sh -c 'b=$(basename {} .cpp); [ '$O'/$b.o -nt {} ] && [ '$O'/$b.o -nt '$S'/MotelSite.h ] && [ '$O'/$b.o -nt /tmp/op/stub/CoreMinimal.h ] && ! ls '$S'/Opening*.h 2>/dev/null | xargs -r -I@ find @ -newer '$O'/$b.o | grep -q . || g++ -std=c++20 -O1 -fpermissive -DSuper=AActor -w -I/tmp/op/stub -I'$S' -c {} -o '$O'/$b.o 2>'$O'/$b.err || { echo FAIL $b; grep error '$O'/$b.err | head -6; }'
