"""Compare rings.c with a plain Python brute force and check the symmetry reduction. usage: test_small.py path/to/rings"""
import subprocess, sys
exe = sys.argv[1]
def brute(n, k):
    cells = [(x, y) for x in range(n) for y in range(n)]; out = set()
    def go(i, pts, used):
        if len(pts) == k: out.add(frozenset(pts)); return
        for j in range(i, len(cells)):
            x, y = cells[j]; ds = [(x-a)**2+(y-b)**2 for a, b in pts]
            if len(set(ds)) == len(ds) and not used & set(ds): go(j+1, pts+[(x, y)], used | set(ds))
    go(0, [], set()); return out
def call(n, k, mode):
    return subprocess.run([exe, str(n), str(k), mode, '3'], capture_output=True, text=True, check=True).stdout
def syms(s, n):
    f = [lambda x, y: (x, y), lambda x, y: (n-1-x, y), lambda x, y: (x, n-1-y), lambda x, y: (n-1-x, n-1-y)]
    return {frozenset(g(*p) for p in s) for g in f} | {frozenset(g(p[1], p[0]) for p in s) for g in f}
bad = 0
for n, k in [(4,4),(5,4),(5,5),(6,5),(6,6),(7,6),(7,7),(6,7),(8,8)]:
    truth = brute(n, k)
    allc = int(call(n, k, 'all').split('solutions=')[1].split()[0])
    got = {frozenset(tuple(map(int, c.split(','))) for c in l.split()[1:]) for l in call(n, k, 'sym').splitlines() if l.startswith('SOL')}
    full = set().union(*[syms(s, n) for s in got]) if got else set()
    ok = allc == len(truth) and full == truth; bad += not ok
    print(n, k, 'brute', len(truth), 'all', allc, 'sym', len(got), 'expanded', len(full), 'OK' if ok else 'MISMATCH', flush=True)
sys.exit(bad)
