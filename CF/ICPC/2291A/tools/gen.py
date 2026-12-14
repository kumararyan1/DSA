#!/usr/bin/env python3
"""Instance generator for Codeforces 2291A (Multi-Agent Collaboration Routing).

Every generated instance is guaranteed to be feasible: the position intervals and the
precedence edges are built around a hidden order and the budget is never below the
token cost of that hidden order.

    gen.py FAMILY SEED N            write one instance with N agents to stdout
    gen.py --list                   list the families

Families (the statement says the final tests contain controlled families in which
each of the three order-dependent terms - token cost, collaboration gain, risk -
matters, so the generator mirrors that):

  plain        everything uniform; a few edges, moderately loose intervals
  cost         gain and risk are zero: only the token cost matters, budget is tight
  budget       hidden order = cheapest unconstrained order, tight intervals, budget a hair above
  gain         prices are 1, outputs are tiny and the budget is huge: the cost is irrelevant
  gain_norisk  like gain, but every risk is zero (pure maximum Hamiltonian path)
  risk         most risks are tiny, a few are huge; loose budget
  prec         up to 5000 precedence edges, free positions
  tight        every agent may move only 0-2 positions, plus precedence edges
  cluster      agents form groups; gain is high inside a group and low between groups
  mixed        a random mix of all of the above knobs
  tiny         like plain but meant for N <= 8 (brute-force checking)
"""
import argparse
import random
import sys

MAX_B = 10 ** 15


def real(x):
    """Format like the statement: 1-3 digits, optional point, 1-3 fraction digits."""
    d = random.randint(0, 3)
    return f"{x:.{d}f}"


def token_cost(order, L0, O, PIN, POUT):
    ctx = L0
    c = 0
    for a in order:
        c += PIN[a] * ctx + POUT[a] * O[a]
        ctx += O[a]
    return c


def make(family, n):
    rng = random.Random()
    L0 = rng.randint(1, 200000)

    # --- knobs, defaults = "plain" ---
    gain_mode = "uniform"      # uniform | zero | cluster
    risk_mode = "uniform"      # uniform | zero | heavy
    price_mode = "uniform"     # uniform | one
    out_max = 50000
    edge_frac = 0.05           # fraction of all ordered pairs that become precedence edges
    edge_max = 5000
    slack = (0, max(0, n // 4))  # how far an agent may move from its hidden position
    hidden_mode = "random"     # random | sorted
    budget_factor = (1.0, 4.0)  # B = cost(hidden order) * uniform(a, b)
    fixed_budget = None

    if family == "cost":
        gain_mode, risk_mode = "zero", "zero"
        budget_factor = (1.0, 1.3)
    elif family == "budget":
        gain_mode = rng.choice(["uniform", "zero", "cluster"])
        risk_mode = rng.choice(["uniform", "zero"])
        hidden_mode = "sorted"
        slack = (0, 2)
        budget_factor = (1.0, 1.05)
    elif family in ("gain", "gain_norisk"):
        price_mode, out_max = "one", 60
        fixed_budget = MAX_B
        risk_mode = "zero" if family == "gain_norisk" else "uniform"
        gain_mode = rng.choice(["uniform", "cluster"])
    elif family == "risk":
        risk_mode = "heavy"
        budget_factor = (5.0, 50.0)
    elif family == "prec":
        edge_frac = 1.0
        slack = (n, n)          # no position restriction at all
        budget_factor = (1.0, 2.0)
    elif family == "tight":
        slack = (0, 2)
        edge_frac = 0.3
        budget_factor = (1.0, 1.5)
    elif family == "cluster":
        gain_mode = "cluster"
        budget_factor = (3.0, 30.0)
    elif family == "mixed":
        gain_mode = rng.choice(["uniform", "zero", "cluster"])
        risk_mode = rng.choice(["uniform", "zero", "heavy"])
        price_mode = rng.choice(["uniform", "one"])
        if price_mode == "one":
            out_max = 60
        edge_frac = rng.choice([0.0, 0.02, 0.3, 1.0])
        s = rng.choice([0, 1, 2, n // 4, n])
        slack = (0, s)
        hidden_mode = rng.choice(["random", "sorted"])
        budget_factor = rng.choice([(1.0, 1.05), (1.0, 1.5), (1.0, 4.0), (5.0, 50.0)])

    Q = [round(rng.uniform(0, 100), 3) for _ in range(n)]
    O = [rng.randint(0, out_max) for _ in range(n)]
    if price_mode == "one":
        PIN = [1] * n
        POUT = [1] * n
    else:
        PIN = [rng.randint(1, 10000) for _ in range(n)]
        POUT = [rng.randint(1, 10000) for _ in range(n)]

    # --- hidden order: the instance is feasible for it by construction ---
    agents = list(range(n))
    rng.shuffle(agents)
    if hidden_mode == "sorted":
        # ascending O / p_in is the cheapest order without constraints (exchange argument)
        agents.sort(key=lambda a: O[a] / PIN[a])
    place = [0] * n
    for k, a in enumerate(agents):
        place[a] = k

    # --- position intervals ---
    lo, hi = slack
    L = [max(0, place[a] - rng.randint(lo, hi)) for a in range(n)]
    R = [min(n - 1, place[a] + rng.randint(lo, hi)) for a in range(n)]

    # --- precedence edges, all consistent with the hidden order ---
    pairs = [(u, v) for u in range(n) for v in range(n) if place[u] < place[v]]
    rng.shuffle(pairs)
    m = min(edge_max, int(len(pairs) * edge_frac))
    edges = pairs[:m]
    rng.shuffle(edges)

    # --- gain and risk ---
    if gain_mode == "cluster":
        k = max(1, min(n, rng.randint(2, 12)))
        grp = [rng.randrange(k) for _ in range(n)]
        S = [[0] * n for _ in range(n)]
        for i in range(n):
            for j in range(n):
                if i == j:
                    continue
                if grp[i] == grp[j]:
                    S[i][j] = round(rng.uniform(60, 100), 3)
                elif (grp[i] + 1) % k == grp[j]:
                    S[i][j] = round(rng.uniform(20, 60), 3)
                else:
                    S[i][j] = round(rng.uniform(0, 15), 3)
    elif gain_mode == "zero":
        S = [[0] * n for _ in range(n)]
    else:
        S = [[0 if i == j else round(rng.uniform(0, 100), 3) for j in range(n)] for i in range(n)]

    if risk_mode == "zero":
        Rk = [[0] * n for _ in range(n)]
    elif risk_mode == "heavy":
        Rk = [[0] * n for _ in range(n)]
        for i in range(n):
            for j in range(n):
                if i == j:
                    continue
                Rk[i][j] = round(rng.uniform(0, 0.05), 3) if rng.random() < 0.7 else round(rng.uniform(0.05, 1), 3)
    else:
        Rk = [[0 if i == j else round(rng.uniform(0, 1), 3) for j in range(n)] for i in range(n)]

    # --- budget ---
    hidden_cost = token_cost(agents, L0, O, PIN, POUT)
    if fixed_budget is not None:
        B = fixed_budget
    else:
        B = min(MAX_B, max(1, int(hidden_cost * rng.uniform(*budget_factor)) + 1))

    return dict(n=n, L0=L0, B=B, Q=Q, O=O, PIN=PIN, POUT=POUT, S=S, R=Rk, edges=edges, L=L, Rpos=R)


def render(inst):
    n = inst["n"]
    out = [f"{n} {inst['L0']} {inst['B']}"]
    for i in range(n):
        out.append(f"{real(inst['Q'][i])} {inst['O'][i]} {inst['PIN'][i]} {inst['POUT'][i]}")
    for row in inst["S"]:
        out.append(" ".join(real(x) for x in row))
    for row in inst["R"]:
        out.append(" ".join(real(x) for x in row))
    out.append(str(len(inst["edges"])))
    for u, v in inst["edges"]:
        out.append(f"{u + 1} {v + 1}")
    for i in range(n):
        out.append(f"{inst['L'][i] + 1} {inst['Rpos'][i] + 1}")
    return "\n".join(out) + "\n"


FAMILIES = ["plain", "cost", "budget", "gain", "gain_norisk", "risk", "prec", "tight", "cluster", "mixed", "tiny"]

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("family", nargs="?")
    ap.add_argument("seed", nargs="?", type=int)
    ap.add_argument("n", nargs="?", type=int)
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    if a.list:
        print("\n".join(FAMILIES))
        sys.exit(0)
    if a.family not in FAMILIES or a.seed is None or a.n is None:
        sys.exit(__doc__)
    random.seed(a.seed * 1000003 + a.n)
    sys.stdout.write(render(make(a.family, a.n)))
