#!/usr/bin/env python3
"""Score a solver on a directory of instances with the official local scorer.

    run_tests.py TESTDIR --solver ../build/A [--scorer ../local_scorer] [--jobs 4]
                         [--only SUBSTRING] [--timeout 10] [--verbose]

For every *.in file the solver is run (stdin = instance), its output is saved next to
it as *.out and scored. The report lists validity, points and wall time per instance,
the totals per family and the grand total. The exit code is 1 if any output is invalid.
"""
import argparse
import glob
import os
import re
import subprocess
import sys
import time
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor


def run_one(solver, scorer, path, timeout):
    with open(path, "rb") as f:
        data = f.read()
    t0 = time.time()
    try:
        p = subprocess.run([solver], input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout)
    except subprocess.TimeoutExpired:
        return dict(ok=False, pts=0.0, reason="wall-clock timeout", wall=timeout, err="")
    wall = time.time() - t0
    outpath = path[:-3] + ".out"
    with open(outpath, "wb") as f:
        f.write(p.stdout)
    s = subprocess.run([scorer, path, outpath], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = s.stdout.decode()
    ok = "valid: yes" in text
    m = re.search(r"points:\s*([0-9.]+)", text)
    pts = float(m.group(1)) if (ok and m) else 0.0
    reason = ""
    if not ok:
        m = re.search(r"reason:\s*(.*)", text)
        reason = m.group(1).strip() if m else text.strip()[:80]
    return dict(ok=ok, pts=pts, reason=reason, wall=wall, err=p.stderr.decode())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("testdir")
    ap.add_argument("--solver", required=True)
    ap.add_argument("--scorer", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "local_scorer"))
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--only", default="")
    ap.add_argument("--timeout", type=float, default=10.0)
    ap.add_argument("--verbose", action="store_true", help="print per-instance details")
    a = ap.parse_args()
    tests = sorted(glob.glob(os.path.join(a.testdir, "*.in")))
    if a.only:
        tests = [t for t in tests if a.only in os.path.basename(t)]
    if not tests:
        sys.exit("no tests found")
    # largest first so the thread pool stays busy
    tests.sort(key=lambda t: -os.path.getsize(t))
    with ThreadPoolExecutor(max_workers=a.jobs) as ex:
        results = list(ex.map(lambda t: run_one(a.solver, a.scorer, t, a.timeout), tests))
    per_file = dict(zip(tests, results))
    tests.sort()
    tot = defaultdict(lambda: [0.0, 0, 0])  # family -> [points, valid, count]
    bad = 0
    slowest = 0.0
    for t in tests:
        r = per_file[t]
        fam = os.path.basename(t).split("_")[0]
        tot[fam][0] += r["pts"]
        tot[fam][1] += r["ok"]
        tot[fam][2] += 1
        bad += not r["ok"]
        slowest = max(slowest, r["wall"])
        if a.verbose or not r["ok"]:
            line = f"{os.path.basename(t):32s} valid={int(r['ok'])} points={r['pts']:10.6f} wall={r['wall']:5.2f}s"
            if r["reason"]:
                line += f"  REASON: {r['reason']}"
            if r["err"].strip():
                line += "  stderr: " + " | ".join(r["err"].strip().splitlines()[-3:])
            print(line)
    print("-" * 70)
    grand = 0.0
    for fam in sorted(tot):
        p, v, c = tot[fam]
        grand += p
        print(f"{fam:12s} points={p:11.4f}  valid={v}/{c}  avg={p / c:8.4f}")
    print(f"{'TOTAL':12s} points={grand:11.4f}  invalid={bad}  slowest run={slowest:.2f}s")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
