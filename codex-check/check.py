"""Check the excerpt examples and then sources/candidate.txt with integer arithmetic."""

from itertools import combinations
from pathlib import Path


def parse(text):
    points = []
    for token in text.split():
        x, y = token.split(",")
        points.append((int(x), int(y)))
    if not points:
        raise ValueError("empty point list")
    return points


def check(points):
    # Count unordered pairs of distinct locations. Check repeated input separately.
    unique = sorted(set(points))
    xs, ys = zip(*unique)
    width = max(xs) - min(xs) + 1
    height = max(ys) - min(ys) + 1
    squares = set()
    for (x, y), (u, v) in combinations(unique, 2):
        squares.add((x - u) ** 2 + (y - v) ** 2)
    n = len(unique)
    pairs = n * (n - 1) // 2
    valid = n == len(points) and len(squares) == pairs
    return valid, n, width, height, pairs, len(squares)


def self_test():
    # Each example gives its expected bounding dimensions in lattice points.
    examples = [
        # A193838
        (3, 3, 2, "1,2 3,1 3,2"),
        (8, 9, 7, "1,1 1,4 2,2 6,1 7,6 7,7 9,2 9,4"),
        (12, 15, 15, "0,0 1,0 1,12 3,0 7,0 7,14 9,4 12,11 13,3 13,8 14,2 14,13"),
        (13, 16, 16, "1,1 2,2 2,16 4,14 6,14 7,16 8,8 11,2 11,5 13,15 13,16 16,1 16,8"),
        # A271490
        (10, 11, 11, "0,0 0,2 0,3 0,7 1,10 5,4 6,0 8,7 9,8 10,10"),
        (10, 11, 11, "0,0 0,6 0,7 1,2 4,10 7,8 7,10 9,2 9,6 10,5"),
        (11, 12, 13, "0,0 0,1 0,9 0,12 2,0 5,3 6,12 7,0 8,4 10,10 11,11"),
        (14, 18, 18, "0,4 0,11 1,0 2,1 6,8 6,13 10,3 12,14 14,1 15,17 17,2 17,8 17,16 17,17"),
    ]
    for n, w, h, text in examples:
        count = n * (n - 1) // 2
        if check(parse(text)) != (True, n, w, h, count, count):
            raise AssertionError(f"unexpected example result for {text}")

    broken = [
        "0,0 1,0 0,1",      # two unit distances
        "0,0 3,4 5,0",      # 3^2 + 4^2 = 5^2
        "0,0 1,0 0,0",      # repeated point
    ]
    for text in broken:
        if check(parse(text))[0]:
            raise AssertionError(f"accepted broken input {text}")
    print(f"Self-test: {len(examples)} examples accepted, {len(broken)} broken inputs rejected")


if __name__ == "__main__":
    self_test()
    path = Path(__file__).parent / "sources" / "candidate.txt"
    points = parse(path.read_text(encoding="utf-8"))
    valid, n, width, height, pairs, distances = check(points)
    k = max(width, height)
    print(f"Candidate: {len(points)} entries, {n} different points")
    print(f"Bounding grid: {width} x {height}; smallest square: {k} x {k}")
    print(f"Unordered pairs: {pairs}, distinct squared distances: {distances}")
    print("PASS" if valid else "FAIL")
    raise SystemExit(0 if valid else 1)
