#!/usr/bin/env python3
"""Build a reproducible test suite for Codeforces 2291A.

    make_tests.py OUTDIR [--small] [--seeds 3]

Writes instances named FAMILY_SEED_nN.in into OUTDIR (created if needed).
--small keeps only instances with N <= 60 (small enough to keep in git).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FAMILIES = ["plain", "cost", "budget", "gain", "gain_norisk", "risk", "prec", "tight", "cluster", "mixed"]
SMALL_N = [1, 2, 3, 4, 5, 7, 10, 20, 40, 60]
BIG_N = [120, 250, 500]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("outdir")
    ap.add_argument("--small", action="store_true", help="only N <= 60")
    ap.add_argument("--seeds", type=int, default=3)
    ap.add_argument("--only", default="", help="comma separated list of families")
    a = ap.parse_args()
    os.makedirs(a.outdir, exist_ok=True)
    fams = [f for f in FAMILIES if not a.only or f in a.only.split(",")]
    sizes = SMALL_N + ([] if a.small else BIG_N)
    count = 0
    for fam in fams:
        for seed in range(a.seeds):
            for n in sizes:
                # every family should also be exercised on tiny inputs
                name = f"{fam}_{seed}_n{n}.in"
                path = os.path.join(a.outdir, name)
                if os.path.exists(path):
                    continue
                with open(path, "w") as f:
                    subprocess.run([sys.executable, os.path.join(HERE, "gen.py"), fam, str(seed), str(n)],
                                   stdout=f, check=True)
                count += 1
    print(f"wrote {count} new instances into {a.outdir}")


if __name__ == "__main__":
    main()
