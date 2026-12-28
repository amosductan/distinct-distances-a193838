/-!
# 15 points on a 19 x 19 grid with all distances different

Squared distances are compared, so everything is integer arithmetic. The kernel evaluates the check by `decide`.
-/

namespace Grid1208

def sqDist (p q : Int × Int) : Int :=
  (p.1 - q.1) * (p.1 - q.1) + (p.2 - q.2) * (p.2 - q.2)

/-- Squared distances over all pairs of positions `i < j`. -/
def pairDists : List (Int × Int) → List Int
  | [] => []
  | p :: ps => ps.map (sqDist p) ++ pairDists ps

/-- `ps` is a list of `k` different points of `{0, ..., n-1}²`, no two pairs of which are equally far apart. -/
def IsDistinctDistance (n k : Nat) (ps : List (Int × Int)) : Prop :=
  ps.length = k ∧ ps.Nodup ∧ (∀ p ∈ ps, 0 ≤ p.1 ∧ p.1 < n ∧ 0 ≤ p.2 ∧ p.2 < n) ∧ (pairDists ps).Nodup

instance (n k : Nat) (ps : List (Int × Int)) : Decidable (IsDistinctDistance n k ps) := by
  unfold IsDistinctDistance; infer_instance

def points : List (Int × Int) :=
  [(0, 3), (0, 5), (0, 14), (1, 0), (1, 13), (1, 18), (6, 2), (6, 3), (9, 0), (10, 12), (13, 0), (14, 7),
   (15, 18), (16, 16), (18, 18)]

set_option maxRecDepth 100000 in
theorem fifteen_points_19x19 : ∃ ps, IsDistinctDistance 19 15 ps := ⟨points, by decide⟩

example : (pairDists points).length = 105 := by decide
-- the check can fail: three points in a row repeat a distance
example : ¬ IsDistinctDistance 3 3 [(0, 0), (0, 1), (0, 2)] := by decide

end Grid1208

#print axioms Grid1208.fifteen_points_19x19
