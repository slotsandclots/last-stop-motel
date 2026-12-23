bash /tmp/op/buildO.sh && cd /tmp/op && g++ -std=c++20 -O2 -fpermissive -w -DSuper=AActor -Istub -I/tmp/old/Source/LastStopMotel dump.cpp obj/*.o -o dump && ./dump op.jsonl 24 && ls -la op.jsonl*
