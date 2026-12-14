# Codeforces 2291A - Multi-Agent Collaboration Routing

ICPC 2026 Online Challenge 2 powered by Huawei. <https://codeforces.com/contest/2291/problem/A>

This is an optimisation problem: any valid execution order is accepted and the score is
computed from the order, so the job is (1) never emit an invalid order and (2) make the
order as good as possible within the 5 second limit.

| File | Purpose |
| --- | --- |
| `A.cpp` | the solution (single file, submit this) |
| `local_scorer.cpp` | the official local scorer from the contest materials (copy of `CF/files/local_scorer.cpp`) |
| `NOTES.md` | this document: intuition, algorithm, results |
| `tools/gen.py` | instance generator with 11 families |
| `tools/make_tests.py` | builds a reproducible test suite from the generator |
| `tools/run_tests.py` | runs the solver on a directory and scores it with the official scorer |
| `tools/brute.py` | brute force for tiny instances (best possible points) |
| `tools/stress_tiny.py` | random tiny instances: validity + optimality against the brute force |
| `tests/samples/` | the two samples from the statement, with the expected outputs |
| `tests/suite/` | small generated instances (N <= 60), kept in git |
| `tests/gen/` | the full generated suite including N = 500 (about 90 MB, not kept in git) |

## 1. What is being scored

For an order pi:

* `Cost = sum_k ( p_in[pi_k] * T_k + p_out[pi_k] * O[pi_k] )` with `T_k = L0 + (output of all earlier agents)`
* `G = sum_k S[pi_k][pi_{k+1}]` and `E = sum_k R[pi_k][pi_{k+1}]` (consecutive pairs only)
* `Points = 100 * (Q + G) / U * exp(-Cost / B) * exp(-0.002 * E)`, `U = Q + 100(N-1)`

Hard constraints: every agent once, `l_i <= pos(i) <= r_i`, `pos(u) < pos(v)` for every
precedence edge, `Cost <= B`. One violation means 0 points for that test.

Everything is multiplied, so it is natural to maximise the logarithm:

```
F(pi) = ln(Q + G) - Cost / B - 0.002 * E          (Points = const * exp(F))
```

## 2. Intuition

### 2.1 The token cost is a sorting problem

Split the cost into an order-independent part and an order-dependent part:

```
Cost = L0 * sum(p_in)  +  sum(p_out[i] * O[i])  +  sum_{i before j} p_in[j] * O[i]
       \_______________ constant ______________/   \____ depends on the order ____/
```

The order-dependent part says: the output of an agent is paid for again by the input
price of every agent that runs after it. Compare two agents i and j that are next to
each other. Putting i first adds `p_in[j] * O[i]`, putting j first adds `p_in[i] * O[j]`.
So i should go first exactly when

```
O[i] / p_in[i]  <  O[j] / p_in[j]
```

and swapping any wrong pair never increases the cost, so **the cheapest order without
constraints is the agents sorted by `O / p_in` ascending**: agents that talk a lot and
are cheap to feed go first, agents that are expensive to feed go last. (This is the same
exchange argument as Smith's ratio rule in scheduling.)

### 2.2 Gain and risk are a travelling-salesman path

Only consecutive agents interact, so `G` and `E` are the length of a Hamiltonian path
through a complete directed graph whose arc weights are `S` (to maximise) and `R` (to
minimise). Finding the best such path is NP-hard, and it is coupled with the cost term
and the constraints, so there is no exact algorithm for N = 500; local search it is.

### 2.3 Exchange rates: what is one unit of each worth?

Take the derivative of `F`:

```
d F = dG / (Q + G)   -   dCost / B   -   0.002 * dE
```

* one point of collaboration gain is worth `1 / (Q + G)`,
* one unit of token cost is worth `1 / B`,
* one unit of risk is worth `0.002`.

So the whole problem is a path problem with arc weight `S - k * R`, `k = 0.002 * (Q + G)`,
plus a cost term, and `k` tells how risk and gain compare:

| Q + G | one unit of risk is worth this many points of gain |
| --- | --- |
| 5,000 (N = 100, small Q) | 10 |
| 50,000 (N = 500, average values) | 100 |
| 75,000 (N = 500, everything maximal) | 150 |

Because an arc's gain is at most 100, an arc with risk above `100 / k` is never worth
taking, and with 3-decimal risks the smallest nonzero risk step (0.001) is already worth
`k / 1000` points of gain. Risk looks tiny in the input (`0 <= R <= 1`) but it is the
same order of magnitude as the gain.

In the same way, one point of gain is worth `(Q + G) / B` units of cost. Since costs go
up to about 10^13 and `B` can be anywhere in `[1, 10^15]`, the budget decides the regime:

* `B` small: the `exp(-Cost / B)` factor dominates; the order is "mostly the sorted
  order", perturbed where the constraints force it or where a perturbation is cheap.
* `B` huge: the cost is irrelevant and the problem is the gain/risk path.
* in between: both matter and the solver has to trade them against each other. A solver
  that optimises only one of the terms loses a lot on the other families.

### 2.4 Constraints

* Position intervals are release times and deadlines at once. Two propagations along the
  precedence graph give tighter, implied bounds that help the greedy construction:
  `l'_v = max(l_v, max_{u->v} l'_u + 1)` and `r'_u = min(r_u, min_{u->v} r'_v - 1)`.
* Two natural greedy constructions are: forward, *earliest deadline first* among agents
  whose predecessors are all placed; and backward, *latest release first* among agents
  whose successors are all placed. With only deadlines (or only release times) one of
  them is optimal; with both, problem and precedence they are heuristics, so they are
  only used as a starting point and a repair search backs them up.
* The budget is just another constraint, but unlike the others it cannot be checked
  agent by agent: it is checked exactly (integer arithmetic, the same formula as the
  scorer) for every candidate move.

## 3. Algorithm

```
read input (custom parser, every real as an integer x1000)
if N <= 10: enumerate every valid order, output the best            -> provably optimal
find a valid starting order:
    a) greedy / sorted-by-ratio / identity: if one of them is valid, use it
    b) if one satisfies intervals + precedence but costs too much:
       anneal on the budget overflow (intervals + precedence stay hard)
    c) anneal on a penalty = interval distances + precedence violation distances
    d) anneal on penalty + overflow with everything soft
optimise F by simulated annealing that only ever applies moves keeping the order valid
final polish: repeated best single-agent relocation
validate the chosen order once more from scratch, print it
```

### Moves

| move | what changes |
| --- | --- |
| adjacent swap | two neighbours (the finest-grained move for the cost term) |
| swap | two agents at arbitrary positions exchange places |
| relocate | one agent, or a block of 2-3 agents (optionally reversed), is inserted elsewhere |
| reverse | a segment of up to 60 positions is reversed (2-opt) |

Every move is evaluated in O(1) for the gain/risk part (at most 6 arcs change), in O(1)
for the cost part (range sums of `O` and `p_in` over positions, kept as lazy prefix
sums) and in O(moved agents x degree) for the constraints. The annealing therefore runs
several million moves per second on N = 500.

Why these moves: relocating an agent is what fixes the cost term (it is how a wrong
element moves towards its place in the sorted order), swaps and reversals are what fix
the path terms (they reconnect up to four arcs at once), and adjacent swaps are needed
because they are the only moves that are still allowed when the intervals are tight.

### Temperatures

The scale of `F` differs enormously between instances (a gain point is worth `1/(Q+G)`,
a cost unit is worth `1/B`), so the start and end temperatures are not constants: the
solver samples random moves from the starting order and sets them to a multiple of the
median absolute change. The temperature then decays geometrically with wall-clock time.

### Why the annealing never leaves the valid region

It starts from a valid order and a move is applied only if every agent whose position
changed is still inside its interval, all precedence edges of those agents still hold,
and the new total cost is at most `B`. Feasible orders are therefore an invariant, and
the best order seen is always a valid answer. Crossing through invalid orders is only
done by the dedicated repair stages (c, d), which treat the violations as penalties and
hand over to the optimisation stage the moment they reach zero.

## 4. Validity: how it is protected and tested

* Integer arithmetic everywhere: gains, risks and `Q` are read as integers times 1000,
  the cost is computed with the same `long long` formula as the scorer.
* `g++ -DSELFCHECK` rebuilds the solver so that after **every applied move** the gain,
  risk, cost, violation count and prefix sums are recomputed from scratch and compared.
  This caught a real bug during development (gain and risk packed into one integer were
  decoded wrongly whenever the risk *decreased*), which is why the two are now stored
  separately.
* `tools/stress_tiny.py` compares the solver with brute force on random instances with
  N <= 8.
* `tools/run_tests.py` scores every generated instance with the official scorer and
  fails if any output is invalid.

## 5. Reproducing

```bash
cd CF/ICPC/2291A
g++ -O2 -std=c++17 local_scorer.cpp -o local_scorer

# the two samples
g++ -O2 -std=c++17 -DVERBOSE A.cpp -o build/A && ./build/A < tests/samples/sample1.in | tee build/s1.out
./local_scorer tests/samples/sample1.in build/s1.out

# tiny instances against brute force (fast build, self-check on)
g++ -O2 -std=c++17 -DSELFCHECK -DTIME_BUDGET=0.3 A.cpp -o build/A_tiny
python3 tools/stress_tiny.py --solver build/A_tiny --rounds 400

# full suite: 10 families x 3 seeds x 13 sizes, scored with the official scorer
python3 tools/make_tests.py tests/gen --seeds 3
python3 tools/run_tests.py tests/gen --solver build/A --jobs 6
```

## 6. Results

(filled in below from the runs)
