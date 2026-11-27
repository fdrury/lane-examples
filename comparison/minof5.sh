#!/bin/bash
# usage: minof5.sh label cmd...   prints the minimum wall time in seconds of 5 runs
label=$1; shift
best=999999
for i in 1 2 3 4 5; do
  s=$(date +%s.%N)
  "$@" > /tmp/minof5.out 2>&1
  e=$(date +%s.%N)
  t=$(echo "$e - $s" | bc -l)
  if (( $(echo "$t < $best" | bc -l) )); then best=$t; fi
done
printf "%-28s min %.3f s   (%s)\n" "$label" "$best" "$(tr '\n' ' ' < /tmp/minof5.out | cut -c1-60)"
