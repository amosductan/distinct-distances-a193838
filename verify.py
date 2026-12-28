"""Check HIT lines independently of the C code: python verify.py runs/*.log"""
import re, sys
from itertools import combinations
for path in sys.argv[1:]:
    for line in open(path, encoding="utf-8"):
        m = re.match(r"HIT N=(\d+) K=(\d+) t=\S+ (.*)", line)
        if not m:
            continue
        n, k = int(m[1]), int(m[2])
        pts = [tuple(map(int, p.split(","))) for p in m[3].split()]
        d = [(a - c) ** 2 + (b - e) ** 2 for (a, b), (c, e) in combinations(pts, 2)]
        ok = len(set(pts)) == k and all(0 <= v < n for p in pts for v in p) and len(set(d)) == k * (k - 1) // 2
        print("OK " if ok else "BAD", n, k, pts)
