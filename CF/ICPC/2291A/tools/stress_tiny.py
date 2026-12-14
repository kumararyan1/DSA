#!/usr/bin/env python3
"""Correctness stress on tiny instances of Codeforces 2291A.

    stress_tiny.py --solver ../build/A_fast [--scorer ../local_scorer] [--rounds 300]

For every round a random family and N in [1, 8] are chosen, an instance is generated,
the solver output is checked with the official scorer and its points are compared with
the brute-force optimum (tools/brute.py). The solver should always be valid; a small
gap to the optimum is reported but only a gap above 1e-6 (relative) counts as a miss.

Use a fast build of the solver for this, e.g. -DTIME_BUDGET=0.05.
"""
import argparse
import itertools
import os
import random
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brute  # noqa: E402
import gen  # noqa: E402

FAMILIES = ["plain", "cost", "budget", "gain", "gain_norisk", "risk", "prec", "tight", "cluster", "mixed"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--solver", required=True)
    ap.add_argument("--scorer", default=os.path.join(HERE, "..", "local_scorer"))
    ap.add_argument("--rounds", type=int, default=300)
    ap.add_argument("--seed", type=int, default=1)
    a = ap.parse_args()
    rng = random.Random(a.seed)
    invalid = 0
    suboptimal = 0
    worst = 0.0
    hist = {}
    with tempfile.TemporaryDirectory() as d:
        for r in range(a.rounds):
            fam = rng.choice(FAMILIES)
            n = rng.randint(1, 8)
            random.seed(rng.randrange(10 ** 9))
            inst_text = gen.render(gen.make(fam, n))
            inp = os.path.join(d, "t.in")
            outp = os.path.join(d, "t.out")
            with open(inp, "w") as f:
                f.write(inst_text)
            with open(inp, "rb") as f:
                p = subprocess.run([a.solver], stdin=f, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60)
            if p.returncode != 0:
                print(f"round {r}: solver exited with {p.returncode}: {p.stderr.decode()[-300:]}")
                keep = os.path.join(HERE, "..", "build", f"stress_fail_{fam}_n{n}_r{r}.in")
                os.makedirs(os.path.dirname(keep), exist_ok=True)
                with open(keep, "w") as f:
                    f.write(inst_text)
                print(f"  instance saved to {os.path.normpath(keep)}")
                invalid += 1
                continue
            with open(outp, "wb") as f:
                f.write(p.stdout)
            s = subprocess.run([a.scorer, inp, outp], stdout=subprocess.PIPE).stdout.decode()
            inst = brute.load(inp)
            best = 0.0
            for o in itertools.permutations(range(n)):
                ok, pts0 = brute.evaluate(inst, o)
                if ok:
                    best = max(best, pts0)
            if "valid: yes" not in s:
                invalid += 1
                print(f"round {r}: INVALID ({fam}, N={n}): {s.strip().splitlines()[1] if len(s.splitlines()) > 1 else s}")
                continue
            pts = float(s.split("points:")[1])
            gap = best - pts
            hist[n] = hist.get(n, 0) + 1
            if gap > 1e-6 * max(1.0, best):
                suboptimal += 1
                print(f"round {r}: suboptimal ({fam}, N={n}): got {pts:.8f}, best {best:.8f}, gap {gap:.2e}")
            worst = max(worst, gap)
    print(f"rounds={a.rounds} invalid={invalid} suboptimal={suboptimal} worst gap={worst:.3e} sizes={sorted(hist.items())}")
    sys.exit(1 if invalid else 0)


if __name__ == "__main__":
    main()
