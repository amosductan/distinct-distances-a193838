# 15 points on a 19 x 19 grid with every distance different (OEIS A193838)

Amos Ductan, 2026-12-28. Code, logs and data: MIT (`LICENSE`). Text: CC BY 4.0. Details: `LICENSE-TEXT.md`.

Archived copy (Zenodo): https://doi.org/10.5281/zenodo.25738939

The programs here were written by AI systems (Anthropic's Claude, and OpenAI Codex for one checker) working at my direction;
I chose the problem and what to claim.

## Result
These 15 points of the 19 x 19 grid (coordinates 0 to 18) have 105 distances between them, all different:

```
(0,3) (0,5) (0,14) (1,0) (1,13) (1,18) (6,2) (6,3) (9,0) (10,12) (13,0) (14,7) (15,18) (16,16) (18,18)
```

An exhaustive computer search found that 15 such points don't fit on an 18 x 18 grid. Together these give **A193838(15) = 19**:
the smallest square grid that holds 15 points with all distances different is 19 x 19.

- "At most 19" is the point set. Anyone can check it by hand or with `verify.py`, and it's proved in Lean 4 (`lean/`).
- "At least 19" is a computer search, not a formal proof. Others reported it first; see below.

The point set also shows A271490(19) >= 15 (the most points on a 19 x 19 grid). I don't know whether 16 fit there.

This relates to [Erdos problem 1208](https://www.erdosproblems.com/1208), which asks how many points with all distances
different can always be found in any set of n points. The square grid is one such set. This is a single finite case and doesn't solve
that problem.

## Earlier work
| Who | When | What |
|---|---|---|
| P. Erdos and R. K. Guy ([paper](https://doi.org/10.5169/seals-27359)) | 1970 | Posed the grid problem |
| [Al Zimmermann's contest](http://azspcs.com/Contest/PointPacking/FinalReport), reported by Dmitry Kamenetsky in A193838 | 2009, 2021 | 14 points on 18 x 18, and 15 on 21 x 21 |
| Fausto A. C. Cariboni, in [A193838](https://oeis.org/A193838) | July 2022 | A193838(14) = 18, and 15 points on 20 x 20, the best I found before this |
| mcassano ([repository](https://github.com/mcassano/make-a-breakthrough)) | 29 Sep 2026 | No 15 points on 18 x 18, by exhaustive search; the earliest public report I found |
| Zichuan Jiang ([repository](https://github.com/Illusory-moon/P02-distinct-distances-18), [A271490](https://oeis.org/A271490)) | December 2026 | No 15 points on 18 x 18, by exhaustive search; on 19 x 19, 15 points with one repeated distance |
| jartox11 ([repository](https://github.com/jartox11/erdos-mining), `problems/1208`) | 22 Dec 2026 | No 15 points on 18 x 18, by exhaustive search; 19 x 19 left open |

I found no earlier 15 points on 19 x 19 in the OEIS entries, those repositories, GitHub searches (code, commits, issues and pull requests)
or web searches on 27 and 28 December 2026. If you know of one, please open an issue and I'll credit it.

The 18 x 18 result isn't new: the search here agrees with the three above. It's a separate program. The AI session that
wrote it hadn't read their source code, but it did know about their work. The README of Jiang's repository, which outlines that method, had been read, and
so had a summary of jartox11's [submission page](https://erdosproblemaday.com/submission/tnvcxb), which lists the smaller grids that
search relies on. The same seven smaller cases are used here. The approach isn't new either: jartox11's search also reduces to smaller
centered squares, and mcassano's also works from the edge inward and counts the distances left.

## Finding the 15 points
`find/ddsearch.c`, mode `beam`: build sets one point at a time, keep the 5,000 partial sets that leave the most usable cells, add a
little noise, and repeat from random starts. It hit after 65 minutes on two processor threads (27 Dec 2026, 2:09 PM Eastern).
An earlier 20-minute run with other seeds, half of it at a narrower width, found nothing; its logs weren't kept.
Logs: `find/results/`.

Checks: `verify.py`; `codex-check/check.py`, written by OpenAI Codex from the OEIS definitions and the 15 points without
seeing any other code here (`codex-check/PROVENANCE.md`); and `lean/N19K15.lean`, accepted by Lean 4 with no axioms.

## Ruling out 18 x 18
`nofit18/rings.c` places points from the edge of the grid inward.

- **Limits from smaller grids.** The cells at least r steps in from the edge form a smaller square, which can hold only so many points.
  That fixes how far in each next point may lie. `chain.sh` first proves the limits it uses, on grids of side 4, 6, 8, 10, 12, 14
  and 16 (a 2 x 2 grid holds 2, since it has only two distances).
- **Symmetry.** The grid's 8 symmetries let the first point be moved to one chosen cell of its orbit.
- **Counting distances.** If the unused distances that are still possible are too few for the points left to place, the branch is dropped.

| Grid | Points | Pieces | Search steps | Solutions |
|---|---|---|---|---|
| 4 x 4 | 5 | 44 | 62 | 0 |
| 6 x 6 | 7 | 201 | 1,708 | 0 |
| 8 x 8 | 8 | 1,656 | 67,058 | 0 |
| 10 x 10 | 10 | 1,114 | 576,544 | 0 |
| 12 x 12 | 11 | 6,797 | 79,015,581 | 0 |
| 14 x 14 | 12 | 11,326 | 3,524,983,487 | 0 |
| 16 x 16 | 14 | 4,938 | 36,112,222,464 | 0 |
| 18 x 18 | 15 | 25,690 | 2,124,523,199,522 | 0 |

It took about 27 hours of processor time, under 6 hours on a laptop with 5 threads. The 18 x 18 run was stopped once
and resumed from its log. In `logs/*.out`, "units" and "nodes" cover the whole run, but "levels", "wall" and "cpu" cover only the last
session; the 27 hours includes an estimate for the first one.

Checks:
- On nine small cases the solutions match a plain Python brute force exactly (`test_small.py`).
- The distance-counting rule gives the same solution lists switched on or off, for 8 points on 9 x 9, 9 on 10 x 10, 10 on 11 x 11
  and 11 on 13 x 13.
- Pointed at the right part of the search, it finds the 15 points on 19 x 19 and jartox11's 14 points on 18 x 18.
- `audit.py` confirms that the logs hold every piece exactly once, with no solutions and matching totals.
- `recount.c`, a plain rewrite of the same search made in a separate AI session, got the same step count on 100 randomly chosen
  pieces of the 18 x 18 run (6.2 billion steps, 0.3% of the total). It uses the same pruning rules, so it checks the program and the
  hardware, not the reasoning behind the rules.

## Reproduce
```
python3 verify.py find/results/n19k15.log
lean lean/N19K15.lean                     # Lean 4, no Mathlib needed
mkdir -p ~/dd && gcc -O3 -march=native -o ~/dd/ddsearch find/ddsearch.c -lm
bash find/run.sh b 5000 0.1 3 1800 4000   # the run that hit; depends on timing, so a repeat may differ
cd nofit18
gunzip -k logs/*.gz && python3 audit.py logs
gcc -O3 -march=native -fopenmp -o rings rings.c -lm && python3 test_small.py ./rings
./rings 11 10 sym 4 | grep SOL | sort | md5sum              # the same with NOCOUNT=1 in front of ./rings
./rings 19 15 find 4 0,3 0,5 0,14 1,0 1,13 1,18 6,2 6,3 9,0 10,12 13,0 14,7 15,18 16,16 18,18   # minutes
./rings 18 14 find 4 0,0 0,2 0,6 0,17 1,0 1,7 9,2 10,6 10,14 13,14 14,0 16,12 16,17 17,9
T=5 bash chain.sh                         # the full search, hours; works in ~/dd and appends to logs/
```
The searches need Linux, gcc and a processor with AVX2.

## OEIS
Not yet submitted (28 Dec 2026). A193838 ended at a(14) = 18 when this was written.
