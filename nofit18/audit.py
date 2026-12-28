"""Audit finished unit logs: every unit exactly once, no solutions, node sum equal to the summary. usage: audit.py LOGDIR [OUTDIR]"""
import re, sys, os
CHAIN = [(4,5),(6,7),(8,8),(10,10),(12,11),(14,12),(16,14),(18,15)]
d = sys.argv[1]; o = sys.argv[2] if len(sys.argv) > 2 else d; bad = 0
for n, k in CHAIN:
    p = f'{d}/n{n}k{k}.units'; s = f'{o}/n{n}k{k}.out'
    m = re.findall(r'N=(\d+) K=(\d+) units=(\d+) ran=\d+ nodes=(\d+) solutions=(\d+)', open(s).read()) if os.path.exists(s) else []
    if not m or not os.path.exists(p): print(n, k, 'NOT FINISHED'); bad += 1; continue
    N, K, units, nodes, sols = map(int, m[-1]); seen = {}; tot = found = junk = dup = 0
    for line in open(p):
        r = re.fullmatch(r'(\d+) (\d+) (\d+) end\n', line)
        if not r: junk += 1; continue
        u, a, b = map(int, r.groups()); dup += u in seen; seen[u] = 1; tot += a; found += b
    ok = (N, K) == (n, k) and set(seen) == set(range(units)) and not (junk or dup or found or sols) and tot == nodes
    bad += not ok; print(n, k, f'units {len(seen)}/{units} nodes {tot} solutions {found} junk {junk} dup {dup}', 'OK' if ok else 'BAD')
print('ALL OK' if not bad else f'{bad} not ok'); sys.exit(bool(bad))
