#!/bin/bash
# run.sh TAG WIDTH NOISE CHUNKS SECS SEED0 : beam search for 15 points on a 19 x 19 grid.
# Stops when runs/FOUND exists (made on a hit by either process) or when the binary fails.
# N and K can be overridden for tests: N=9 K=8 bash run.sh ...
cd "$(dirname "$0")" || exit 1
L=runs/$1.log; N=${N:-19}; K=${K:-15}; BIN=${BIN:-$HOME/dd/ddsearch}
say(){ echo "$* $(TZ=America/New_York date '+%F %T ET')" >> "$L"; }
for ((i=0;i<$4;i++)); do
  [ -e runs/FOUND ] && { say "stopping: runs/FOUND exists"; exit 0; }
  sd=$(($6+i)); say "chunk $i start N=$N K=$K width=$2 noise=$3 seed=$sd"
  nice -n 19 "$BIN" beam $N $K $5 $sd 1 $2 $3 >> "$L" 2>&1 & pid=$!
  while kill -0 $pid 2>/dev/null; do
    sleep 5; [ -e runs/FOUND ] && kill $pid 2>/dev/null
  done
  wait $pid; rc=$?
  grep -q '^HIT' "$L" && { touch runs/FOUND; say "hit"; exit 0; }
  [ -e runs/FOUND ] && continue
  [ $rc -ne 0 ] && { say "ERROR binary exit code $rc, stopped"; exit 1; }
  say "chunk $i end"
done
say "all chunks done"
