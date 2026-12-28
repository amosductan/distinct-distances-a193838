#!/bin/bash
# Proves, in order, every "K points don't fit on N x N" used by the last one: 15 points don't fit on 18 x 18.
# Each step uses only the caps proved by the steps before it. Safe to stop and rerun: finished units are skipped.
# usage (WSL, from this folder): T=THREADS bash chain.sh
mkdir -p ~/dd; exec 9>~/dd/chain.lock; flock -n 9 || { echo "already running"; exit 1; }
B=~/dd/rings_v3
[ -x $B ] || gcc -O3 -march=native -fopenmp -o $B rings.c -lm || exit 1
L=~/dd/nofit18; mkdir -p $L   # live unit logs sit on the Linux disk (the Windows drive is slow); copied here after each grid
for a in "4 5" "6 7" "8 8" "10 10" "12 11" "14 12" "16 14" "18 15"; do set -- $a
  U=$L/n$1k$2.units; touch $U   # drop any half-written line left by a crash, so it can't merge with the next one
  cp $U $U.bak; grep -axE '[0-9]+ [0-9]+ [0-9]+ end' $U > $U.tmp; mv $U.tmp $U
  echo "start N=$1 K=$2 $(date)"; nice -n 19 $B $1 $2 run ${T:-4} $L/n$1k$2.units >> logs/n$1k$2.out || { echo "FAILED $a"; exit 1; }
  cp $L/n$1k$2.units logs/; tail -n 2 logs/n$1k$2.out
  grep -q "solutions=0 " <(tail -2 logs/n$1k$2.out) || { echo "no clean zero-solution summary at $a: read logs/n$1k$2.out; chain stops"; exit 1; }
done; echo "CHAIN DONE $(date)"
python3 audit.py $L logs   # the result counts only if this says ALL OK
