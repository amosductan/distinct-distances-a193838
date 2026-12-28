# Distinct distances on a 19 × 19 grid

Both coordinates range from 0 to 18 inclusive, so the smallest grid square
containing these **15 different points** has 19 lattice points per side.
All **105** unordered pairs have different distances. The checker compares
integer values of `dx² + dy²`, which are equal exactly when the distances are equal.

**From the candidate alone**, A193838(15) ≤ 19 and A271490(19) ≥ 15.
The bounding square applies to this particular set. Another set of 15
points might fit in a smaller square.

**Using the A271490 excerpt's exhaustive-search claim**, no such 15-point
set fits in an 18 × 18 grid. Every smaller grid fits inside that grid, so
**A193838(15) = 19**. The checker did not repeat that search. The excerpt's
14-point example and the same claim also give A271490(18) = 14.
Neither result rules out 16 points on a 19 × 19 grid, so the exact value
of A271490(19) remains undetermined here.

## Output of `python -I -B -S check.py`

```text
Self-test: 8 examples accepted, 3 broken inputs rejected
Candidate: 15 entries, 15 different points
Bounding grid: 19 x 19; smallest square: 19 x 19
Unordered pairs: 105, distinct squared distances: 105
PASS
```
