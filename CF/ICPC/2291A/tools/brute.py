#!/usr/bin/env python3
"""Brute force for tiny instances of Codeforces 2291A: the best possible points.

    brute.py INSTANCE [SOLUTION_OUTPUT]

Prints the optimal number of points and, if a solver output is given, its points and
the gap. Only practical up to about N = 9. Everything here is computed independently
of the C++ solver (plain Python, exact integer arithmetic for the token cost).
"""
import itertools
import math
import sys


def read_tokens(path):
    with open(path) as f:
        return f.read().split()


def load(path):
    t = read_tokens(path)
    p = 0

    def nxt():
        nonlocal p
        v = t[p]
        p += 1
        return v

    n, L0, B = int(nxt()), int(nxt()), int(nxt())
    Q = [0.0] * n
    O = [0] * n
    PIN = [0] * n
    POUT = [0] * n
    for i in range(n):
        Q[i] = float(nxt())
        O[i] = int(nxt())
        PIN[i] = int(nxt())
        POUT[i] = int(nxt())
    S = [[float(nxt()) for _ in range(n)] for _ in range(n)]
    R = [[float(nxt()) for _ in range(n)] for _ in range(n)]
    m = int(nxt())
    edges = [(int(nxt()) - 1, int(nxt()) - 1) for _ in range(m)]
    lo = [0] * n
    hi = [0] * n
    for i in range(n):
        lo[i] = int(nxt()) - 1
        hi[i] = int(nxt()) - 1
    return dict(n=n, L0=L0, B=B, Q=Q, O=O, PIN=PIN, POUT=POUT, S=S, R=R, edges=edges, lo=lo, hi=hi)


def evaluate(inst, order):
    """Return (valid, points) for a 0-based order."""
    n = inst["n"]
    pos = [0] * n
    for k, a in enumerate(order):
        pos[a] = k
    for a in range(n):
        if not (inst["lo"][a] <= pos[a] <= inst["hi"][a]):
            return False, 0.0
    for u, v in inst["edges"]:
        if pos[u] >= pos[v]:
            return False, 0.0
    ctx = inst["L0"]
    cost = 0
    for a in order:
        cost += inst["PIN"][a] * ctx + inst["POUT"][a] * inst["O"][a]
        ctx += inst["O"][a]
    if cost > inst["B"]:
        return False, 0.0
    Q = sum(inst["Q"])
    G = sum(inst["S"][order[k]][order[k + 1]] for k in range(n - 1))
    E = sum(inst["R"][order[k]][order[k + 1]] for k in range(n - 1))
    U = Q + 100.0 * (n - 1)
    quality = 1.0 if U == 0 else (Q + G) / U
    return True, 100.0 * quality * math.exp(-cost / inst["B"]) * math.exp(-0.002 * E)


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    inst = load(sys.argv[1])
    n = inst["n"]
    if n > 10:
        sys.exit("brute.py: N must be at most 10")
    best = -1.0
    valid = 0
    for order in itertools.permutations(range(n)):
        ok, pts = evaluate(inst, order)
        if ok:
            valid += 1
            best = max(best, pts)
    print(f"N={n} valid orders={valid} optimal points={best:.10f}")
    if len(sys.argv) > 2:
        toks = read_tokens(sys.argv[2])
        order = [int(x) - 1 for x in toks]
        ok, pts = evaluate(inst, order)
        flag = "OK" if ok and abs(pts - best) <= 1e-6 * max(1.0, best) else "GAP"
        print(f"solver: valid={ok} points={pts:.10f} gap={best - pts if ok else float('nan'):.10f} {flag}")


if __name__ == "__main__":
    main()
