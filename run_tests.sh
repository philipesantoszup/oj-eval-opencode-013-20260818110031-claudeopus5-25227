#!/bin/bash
# Local test runner for the STLite map assignment.
# Usage: ./run_tests.sh [test names...]   (default: all groups + corner cases)
set -u
ROOT="$(cd "$(dirname "$0")" && pwd)"
WORK=/tmp/opencode/maptest
CXX=${CXX:-g++-13}
FLAGS="-O2 -std=c++17 -Wall"

TESTS=${*:-"one two three four five one.memcheck two.memcheck three.memcheck four.memcheck five.memcheck"}

rm -rf "$WORK"; mkdir -p "$WORK"
cp "$ROOT"/src/map.hpp "$ROOT"/src/utility.hpp "$ROOT"/src/exceptions.hpp "$WORK"/
cp "$ROOT"/data/class-*.hpp "$WORK"/

fail=0
for t in $TESTS; do
    d="$ROOT/data/$t"
    [ -d "$d" ] || { echo "SKIP $t (missing)"; continue; }
    cd "$WORK"
    if ! $CXX $FLAGS -I"$WORK" "$d/code.cpp" -o "prog_$t" 2> "compile_$t.log"; then
        echo "COMPILE FAIL $t"; cat "compile_$t.log"; fail=1; continue
    fi
    rm -f 1.out testans_advance.out
    start=$(date +%s.%N)
    ./"prog_$t" > "stdout_$t.txt" 2>&1
    rc=$?
    end=$(date +%s.%N)
    out="stdout_$t.txt"
    [ -s 1.out ] && out=1.out
    [ -s testans_advance.out ] && out=testans_advance.out
    if [ $rc -ne 0 ]; then
        echo "RUNTIME FAIL $t (exit $rc)"; tail -3 "stdout_$t.txt"; fail=1; continue
    fi
    norm() { tr -d '\r' < "$1" | tr -s ' \n' ' \n'; }
    if diff -q <(norm "$out") <(norm "$d/answer.txt") > /dev/null; then
        printf 'OK   %-16s %.2fs\n' "$t" "$(echo "$end - $start" | bc)"
    else
        printf 'DIFF %-16s %.2fs\n' "$t" "$(echo "$end - $start" | bc)"
        diff <(norm "$out") <(norm "$d/answer.txt") | head -5
        fail=1
    fi
done

# corner cases: compare our implementation against std::map reference
for i in 1 2 3; do
    c="$ROOT/corner_data/$i.cpp"
    [ -f "$c" ] || continue
    cd "$WORK"
    cp "$ROOT"/src/map.hpp ./src.hpp
    sed -i 's/#pragma once//' ./src.hpp
    if ! $CXX $FLAGS -I"$WORK" "$c" -o "corner_$i" 2> "corner_$i.log"; then
        echo "COMPILE FAIL corner$i"; cat "corner_$i.log"; fail=1; continue
    fi
    if ./"corner_$i" > "corner_out_$i.txt" 2>&1 && \
       diff -q "corner_out_$i.txt" <(tr -d '\r' < "$ROOT/corner_data/$i.ans") > /dev/null; then
        echo "OK   corner$i"
    else
        echo "FAIL corner$i"; diff "corner_out_$i.txt" <(tr -d '\r' < "$ROOT/corner_data/$i.ans") | head -5; fail=1
    fi
    rm -f ./src.hpp
done

exit $fail
