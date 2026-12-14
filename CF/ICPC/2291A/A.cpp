// Codeforces 2291A - Multi-Agent Collaboration Routing
// ICPC 2026 Online Challenge 2 powered by Huawei
//
// Heuristic solver. Strategy (see NOTES.md for the intuition):
//   1. find an order that satisfies position intervals + precedence (greedy, else penalty annealing)
//   2. if it is over the budget, push the token cost under B (annealing on the overflow)
//   3. optimise  F = ln(Q + G) - Cost / B - 0.002 * E  (the log of the per-test points, up to a
//      constant) with feasibility-preserving simulated annealing: a move is only ever applied if
//      the resulting order is still valid, so the best order seen is always a valid answer.
//
// Build (submit):     g++ -O2 -std=c++17 A.cpp -o A
// Local experiments:  g++ -O2 -std=c++17 -DTIME_BUDGET=2.0 -DVERBOSE A.cpp -o A
// Debug builds add -DSELFCHECK: every applied move is re-verified from scratch.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace std;

#ifndef TIME_BUDGET
#define TIME_BUDGET 4.45
#endif

// annealing move mix (out of 1000)
#ifndef P_ADJ
#define P_ADJ 250
#endif
#ifndef P_SWAP
#define P_SWAP 200
#endif
#ifndef P_SEG
#define P_SEG 450
#endif
// rest = reversals, length in [2, MAXREV]
#ifndef MAXREV
#define MAXREV 60
#endif
// temperature = multiplier * median |delta| of random moves
#ifndef CT0
#define CT0 1.0
#endif
#ifndef CT1
#define CT1 1e-4
#endif
// weight of the budget overflow (as a fraction of B) in the all-soft stage
#ifndef WB_SOFT
#define WB_SOFT 1000.0
#endif
// instances with at most this many agents are solved by full enumeration
#ifndef EXACT_N
#define EXACT_N 10
#endif
// neighbour-guided moves (out of 1000): try to realise one of the best arcs of a random agent
#ifndef P_NB
#define P_NB 400
#endif
// how many best successors / predecessors are kept per agent
#ifndef NBK
#define NBK 12
#endif

static chrono::steady_clock::time_point g_start;
static inline double nowSec() {
    return chrono::duration<double>(chrono::steady_clock::now() - g_start).count();
}
static long long g_moves = 0;   // applied moves (diagnostics only)
static long long g_iters = 0;   // generated moves (diagnostics only)

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ULL) {}
    inline uint64_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    inline uint32_t below(uint32_t m) { return (uint32_t)(((next() >> 32) * (uint64_t)m) >> 32); }
    inline double uni() { return (double)(next() >> 11) * (1.0 / 9007199254740992.0); }
};

// ------------------------------ fast input ------------------------------
static vector<char> g_in;
static size_t g_ip = 0;

static void loadInput() {
    size_t cap = 1 << 20, len = 0;
    g_in.resize(cap);
    for (;;) {
        if (len == cap) { cap <<= 1; g_in.resize(cap); }
        size_t got = fread(g_in.data() + len, 1, cap - len, stdin);
        if (got == 0) break;
        len += got;
    }
    g_in.resize(len);
}
static inline void skipWs() {
    while (g_ip < g_in.size()) {
        char c = g_in[g_ip];
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f' || c == '\v') ++g_ip;
        else break;
    }
}
static inline int readDigit() {
    if (g_ip < g_in.size() && g_in[g_ip] >= '0' && g_in[g_ip] <= '9') return g_in[g_ip++] - '0';
    return -1;
}
static long long readInt() {
    skipWs();
    long long x = 0;
    for (int d; (d = readDigit()) >= 0;) x = x * 10 + d;
    return x;
}
// non-negative decimal with an optional fraction of at most three digits; returns value * 1000
static long long readReal3() {
    skipWs();
    long long x = 0;
    for (int d; (d = readDigit()) >= 0;) x = x * 10 + d;
    long long fr = 0;
    if (g_ip < g_in.size() && g_in[g_ip] == '.') {
        ++g_ip;
        int fd = 0;
        for (int d; (d = readDigit()) >= 0;) { fr = fr * 10 + d; ++fd; }
        while (fd < 3) { fr *= 10; ++fd; }
    }
    return x * 1000 + fr;
}

// ------------------------------ solver ------------------------------
struct MoveP {
    // 2 = swap positions i<j
    // 3 = move block perm[i..i+L-1] so that it ends at positions j..j+L-1 (optionally reversed)
    // 4 = reverse perm[i..j]
    int kind;
    int i, j, L;
    bool rev;
};
struct Mv {
    long long dG3, dE3, dP, dV;
};

struct Solver {
    int n = 0;
    long long L0 = 0, Bv = 1;
    vector<int> O, PIN, POUT;
    vector<int32_t> Sm;   // collaboration gain * 1000, row-major n x n
    vector<int16_t> Rm;   // error-propagation risk * 1000 (at most 1000), row-major n x n
    vector<int> LO, HI;   // allowed positions, 0-based inclusive
    vector<int> Lp, Rp;   // the same after propagation along the precedence graph
    vector<int> outSt, outLs, inSt, inLs;
    long long Q3 = 0, baseCost = 0;
    bool trivialInt = true, noPrec = true;

    // current order
    vector<int> perm, pos, tmpv, bestPerm;
    long long G3 = 0, E3 = 0, Pc = 0, Vcur = 0;
    vector<long long> preO, prePin;  // lazy prefix sums of O / PIN along positions
    int dirty = 1;                   // pre[*] is valid for indices < dirty
    double bestF = -1e300;
    double medF = 1e-6;  // median |change of F| of a random move (set by calibrate)
    Rng rng{0x51ED270B31F7ULL};

    // ---------------- basic accessors ----------------
    inline long long S3(int a, int b) const { return Sm[(size_t)a * n + b]; }
    inline long long R3(int a, int b) const { return Rm[(size_t)a * n + b]; }
    inline long long curCost() const { return baseCost + Pc; }

    double curF() const {
        long long tot = Q3 + G3;
        double f = (tot > 0) ? log((double)tot * 1e-3) : -1e6;
        return f - (double)curCost() / (double)Bv - 0.002 * 1e-3 * (double)E3;
    }
    // exact change of F (log1p is exact: F uses ln(Q + G))
    inline double dFof(const Mv& mv, long long newCost) const {
        long long tot = Q3 + G3;
        double g = 0;
        if (tot > 0) g = log1p((double)mv.dG3 / (double)tot);
        else if (mv.dG3 > 0) g = 1e6;  // Q + G == 0 scores 0 points; any positive gain leaves that state
        return g - (double)mv.dP / (double)Bv - 0.002 * 1e-3 * (double)mv.dE3;
    }

    // ---------------- construction ----------------
    void build(const vector<pair<int, int>>& edges) {
        outSt.assign(n + 1, 0);
        inSt.assign(n + 1, 0);
        for (const auto& e : edges) {
            ++outSt[e.first + 1];
            ++inSt[e.second + 1];
        }
        for (int a = 0; a < n; ++a) {
            outSt[a + 1] += outSt[a];
            inSt[a + 1] += inSt[a];
        }
        outLs.assign(edges.size(), 0);
        inLs.assign(edges.size(), 0);
        vector<int> co(outSt.begin(), outSt.end() - 1), ci(inSt.begin(), inSt.end() - 1);
        for (const auto& e : edges) {
            outLs[co[e.first]++] = e.second;
            inLs[ci[e.second]++] = e.first;
        }
        noPrec = edges.empty();
        trivialInt = true;
        for (int a = 0; a < n; ++a)
            if (LO[a] != 0 || HI[a] != n - 1) trivialInt = false;
        long long pinSum = 0;
        for (int a = 0; a < n; ++a) {
            pinSum += PIN[a];
            baseCost += (long long)POUT[a] * O[a];
        }
        baseCost += L0 * pinSum;
        perm.assign(n, 0);
        pos.assign(n, 0);
        tmpv.assign(n, 0);
        preO.assign(n + 1, 0);
        prePin.assign(n + 1, 0);
    }

    // l'_v = max(l_v, max_{u->v} l'_u + 1),  r'_u = min(r_u, min_{u->v} r'_v - 1)
    void propagate() {
        Lp = LO;
        Rp = HI;
        if (noPrec) return;
        vector<int> ord;
        ord.reserve(n);
        vector<int> ind(n);
        for (int a = 0; a < n; ++a) ind[a] = inSt[a + 1] - inSt[a];
        for (int a = 0; a < n; ++a)
            if (ind[a] == 0) ord.push_back(a);
        for (size_t h = 0; h < ord.size(); ++h) {
            int v = ord[h];
            for (int e = outSt[v]; e < outSt[v + 1]; ++e)
                if (--ind[outLs[e]] == 0) ord.push_back(outLs[e]);
        }
        for (int v : ord)
            for (int e = outSt[v]; e < outSt[v + 1]; ++e) {
                int w = outLs[e];
                Lp[w] = max(Lp[w], Lp[v] + 1);
            }
        for (int h = (int)ord.size() - 1; h >= 0; --h) {
            int v = ord[h];
            for (int e = inSt[v]; e < inSt[v + 1]; ++e) {
                int u = inLs[e];
                Rp[u] = min(Rp[u], Rp[v] - 1);
            }
        }
    }

    // ---------------- from-scratch values (used for checks and initialisation) ----------------
    long long computePc(const vector<int>& ord) const {
        long long cum = 0, s = 0;
        for (int k = 0; k < n; ++k) {
            s += (long long)PIN[ord[k]] * cum;
            cum += O[ord[k]];
        }
        return s;
    }
    void computeArcs(const vector<int>& ord, long long& g3, long long& e3) const {
        g3 = e3 = 0;
        for (int k = 0; k + 1 < n; ++k) {
            g3 += S3(ord[k], ord[k + 1]);
            e3 += R3(ord[k], ord[k + 1]);
        }
    }
    // interval distances + precedence violation distances of a complete order
    long long computeV(const vector<int>& ord) const {
        vector<int> p(n);
        for (int k = 0; k < n; ++k) p[ord[k]] = k;
        long long v = 0;
        for (int a = 0; a < n; ++a) {
            if (p[a] < LO[a]) v += LO[a] - p[a];
            else if (p[a] > HI[a]) v += p[a] - HI[a];
        }
        for (int a = 0; a < n; ++a)
            for (int e = outSt[a]; e < outSt[a + 1]; ++e)
                if (p[a] >= p[outLs[e]]) v += p[a] - p[outLs[e]] + 1;
        return v;
    }
    long long costOf(const vector<int>& ord) const { return baseCost + computePc(ord); }

    bool validate(const vector<int>& ord) const {
        if ((int)ord.size() != n) return false;
        vector<char> seen(n, 0);
        vector<int> p(n);
        for (int k = 0; k < n; ++k) {
            int a = ord[k];
            if (a < 0 || a >= n || seen[a]) return false;
            seen[a] = 1;
            p[a] = k;
        }
        for (int a = 0; a < n; ++a)
            if (p[a] < LO[a] || p[a] > HI[a]) return false;
        for (int a = 0; a < n; ++a)
            for (int e = outSt[a]; e < outSt[a + 1]; ++e)
                if (p[a] >= p[outLs[e]]) return false;
        return costOf(ord) <= Bv;
    }

    void setPerm(const vector<int>& ord) {
        perm = ord;
        for (int k = 0; k < n; ++k) pos[perm[k]] = k;
        computeArcs(perm, G3, E3);
        Pc = computePc(perm);
        Vcur = computeV(perm);
        dirty = 1;
        preO[0] = prePin[0] = 0;
    }

    // ---------------- lazy prefix sums over positions ----------------
    inline void ensurePre(int k) {  // makes pre[0..k] valid (k <= n)
        if (k < dirty) return;
        for (int t = dirty; t <= k; ++t) {
            int a = perm[t - 1];
            preO[t] = preO[t - 1] + O[a];
            prePin[t] = prePin[t - 1] + PIN[a];
        }
        dirty = k + 1;
    }
    inline long long sumO(int a, int b) {  // O of positions a..b (inclusive)
        if (a > b) return 0;
        ensurePre(b + 1);
        return preO[b + 1] - preO[a];
    }
    inline long long sumPin(int a, int b) {
        if (a > b) return 0;
        ensurePre(b + 1);
        return prePin[b + 1] - prePin[a];
    }

    // ---------------- feasibility / violation of one agent ----------------
    // Two independent parts, both written as "is the agent fine at its new position"
    // (hard mode) or "change of the agent's violation measure" (SOFT mode):
    //   ipShift: position interval
    //   ipPrec : precedence edges of the agent
    // q       : old position of the agent
    // mapPos  : old position -> new position, for every position
    // skipTail: old position -> should an incoming edge with that tail be skipped here?
    //           (edges with both endpoints moving are counted once, at the tail)
    template<bool SOFT, class MapFn, class SkipFn>
    inline bool ipPrec(int q, MapFn mapPos, SkipFn skipTail, long long& dV) const {
        int np = mapPos(q);
        int a = perm[q];
        if (SOFT) {
            long long v = 0;
            for (int e = outSt[a]; e < outSt[a + 1]; ++e) {
                int pu = pos[outLs[e]];
                int pn = mapPos(pu);
                if (np >= pn) v += np - pn + 1;
                if (q >= pu) v -= q - pu + 1;
            }
            for (int e = inSt[a]; e < inSt[a + 1]; ++e) {
                int pu = pos[inLs[e]];
                if (skipTail(pu)) continue;  // counted at the tail
                int pn = mapPos(pu);
                if (pn >= np) v += pn - np + 1;
                if (pu >= q) v -= pu - q + 1;
            }
            dV += v;
            return true;
        }
        for (int e = outSt[a]; e < outSt[a + 1]; ++e)
            if (np >= mapPos(pos[outLs[e]])) return false;
        for (int e = inSt[a]; e < inSt[a + 1]; ++e)
            if (mapPos(pos[inLs[e]]) >= np) return false;
        return true;
    }
    // interval part, for any agent whose position changes
    template<bool SOFT>
    inline bool ipShift(int q, int np, long long& dV) const {
        int a = perm[q];
        if (SOFT) {
            if (np < LO[a]) dV += LO[a] - np;
            else if (np > HI[a]) dV += np - HI[a];
            if (q < LO[a]) dV -= LO[a] - q;
            else if (q > HI[a]) dV -= q - HI[a];
            return true;
        }
        return np >= LO[a] && np <= HI[a];
    }
    // both parts for one agent
    template<bool SOFT, class MapFn, class SkipFn>
    inline bool ipAgent(int q, MapFn mapPos, SkipFn skipTail, long long& dV) const {
        if (!ipShift<SOFT>(q, mapPos(q), dV)) return false;
        if (noPrec) return true;
        return ipPrec<SOFT>(q, mapPos, skipTail, dV);
    }

    // ---------------- moves ----------------
    static inline int mapBlock(int q, int i, int L, int j, bool rev) {
        if (q >= i && q < i + L) {
            int idx = q - i;
            return rev ? (j + L - 1 - idx) : (j + idx);
        }
        if (j < i) {
            if (q >= j && q < i) return q + L;
        } else if (q >= i + L && q <= j + L - 1) {
            return q - L;
        }
        return q;
    }
    inline void addArc(int x, int y, long long sg, long long& dS, long long& dR) const {
        size_t k = (size_t)x * n + y;
        dS += sg * Sm[k];
        dR += sg * Rm[k];
    }

    // move the block perm[i..i+L-1] so that it occupies final positions j..j+L-1 (j != i)
    template<bool SOFT>
    bool evalBlock(int i, int L, int j, bool rev, Mv& mv) {
        auto mapPos = [i, L, j, rev](int q) -> int { return mapBlock(q, i, L, j, rev); };
        int bf = perm[i], bl = perm[i + L - 1];
        long long dS = 0, dR = 0;
        // arcs around the hole that is left behind
        if (i > 0) addArc(perm[i - 1], bf, -1, dS, dR);
        if (i + L < n) addArc(bl, perm[i + L], -1, dS, dR);
        if (i > 0 && i + L < n) addArc(perm[i - 1], perm[i + L], +1, dS, dR);
        // arcs at the destination (indices refer to the order without the block)
        auto oldOf = [i, L](int m) -> int { return m < i ? m : m + L; };
        if (j > 0 && j < n - L) addArc(perm[oldOf(j - 1)], perm[oldOf(j)], -1, dS, dR);
        if (j > 0) addArc(perm[oldOf(j - 1)], rev ? bl : bf, +1, dS, dR);
        if (j < n - L) addArc(rev ? bf : bl, perm[oldOf(j)], +1, dS, dR);
        long long dP = 0, cO = 0, cP = 0, BO = 0, BP = 0;
        for (int k = i; k < i + L; ++k) {
            int a = perm[k];
            BO += O[a];
            BP += PIN[a];
            if (rev) {  // pairs inside the block are reversed
                dP += (long long)O[a] * cP - (long long)PIN[a] * cO;
                cO += O[a];
                cP += PIN[a];
            }
        }
        if (rev)
            for (int k = i; k + 1 < i + L; ++k) {
                addArc(perm[k + 1], perm[k], +1, dS, dR);
                addArc(perm[k], perm[k + 1], -1, dS, dR);
            }
        // agents that change side with respect to the block
        if (j < i) {
            long long SO = sumO(j, i - 1), SP = sumPin(j, i - 1);
            dP += SP * BO - BP * SO;
        } else {
            long long SO = sumO(i + L, j + L - 1), SP = sumPin(i + L, j + L - 1);
            dP += BP * SO - SP * BO;
        }
        mv.dG3 = dS;
        mv.dE3 = dR;
        mv.dP = dP;
        mv.dV = 0;
        // Agents outside the block keep their relative order, so a precedence edge can
        // only be violated through a block agent. The agents that merely shift by L
        // positions between the old and the new place only need their interval checked.
        // (This is what makes a relocation over a long distance cheap.)
        if (!trivialInt) {
            if (j < i) {
                for (int q = j; q < i; ++q)
                    if (!ipShift<SOFT>(q, q + L, mv.dV)) return false;
            } else {
                for (int q = i + L; q <= j + L - 1; ++q)
                    if (!ipShift<SOFT>(q, q - L, mv.dV)) return false;
            }
        }
        // the block agents themselves: interval and precedence
        auto skipTail = [i, L](int pu) -> bool { return pu >= i && pu < i + L; };
        for (int q = i; q < i + L; ++q)
            if (!ipAgent<SOFT>(q, mapPos, skipTail, mv.dV)) return false;
        return true;
    }

    template<bool SOFT>
    bool evalSwap(int i, int j, Mv& mv) {  // i < j
        int a = perm[i], b = perm[j];
        auto mapPos = [i, j](int q) -> int { return q == i ? j : q == j ? i : q; };
        long long dS = 0, dR = 0;
        const int slots[4] = {i - 1, i, j - 1, j};  // affected arcs (k, k+1), ascending
        for (int t = 0; t < 4; ++t) {
            int k = slots[t];
            if (k < 0 || k + 1 >= n) continue;
            if (t > 0 && slots[t - 1] == k) continue;
            int x = perm[k], y = perm[k + 1];
            int x2 = (k == i) ? b : (k == j) ? a : x;
            int y2 = (k + 1 == i) ? b : (k + 1 == j) ? a : y;
            addArc(x, y, -1, dS, dR);
            addArc(x2, y2, +1, dS, dR);
        }
        mv.dG3 = dS;
        mv.dE3 = dR;
        long long SO = 0, SP = 0;
        if (j > i + 1) {
            SO = sumO(i + 1, j - 1);
            SP = sumPin(i + 1, j - 1);
        }
        mv.dP = (long long)PIN[a] * SO + SP * O[b] - SP * O[a] - (long long)PIN[b] * SO +
                (long long)PIN[a] * O[b] - (long long)PIN[b] * O[a];
        mv.dV = 0;
        if (trivialInt && noPrec) return true;
        auto skipTail = [&mapPos](int pu) -> bool { return mapPos(pu) != pu; };
        if (!ipAgent<SOFT>(i, mapPos, skipTail, mv.dV)) return false;
        if (!ipAgent<SOFT>(j, mapPos, skipTail, mv.dV)) return false;
        return true;
    }

    template<bool SOFT>
    bool evalReverse(int i, int j, Mv& mv) {  // i < j
        auto mapPos = [i, j](int q) -> int { return (q >= i && q <= j) ? (i + j - q) : q; };
        long long dS = 0, dR = 0, dP = 0, cO = 0, cP = 0;
        if (i > 0) {
            addArc(perm[i - 1], perm[i], -1, dS, dR);
            addArc(perm[i - 1], perm[j], +1, dS, dR);
        }
        if (j + 1 < n) {
            addArc(perm[j], perm[j + 1], -1, dS, dR);
            addArc(perm[i], perm[j + 1], +1, dS, dR);
        }
        for (int k = i; k < j; ++k) {
            addArc(perm[k], perm[k + 1], -1, dS, dR);
            addArc(perm[k + 1], perm[k], +1, dS, dR);
        }
        for (int k = i; k <= j; ++k) {
            int a = perm[k];
            dP += (long long)O[a] * cP - (long long)PIN[a] * cO;
            cO += O[a];
            cP += PIN[a];
        }
        mv.dG3 = dS;
        mv.dE3 = dR;
        mv.dP = dP;
        mv.dV = 0;
        if (trivialInt && noPrec) return true;
        auto skipTail = [&mapPos](int pu) -> bool { return mapPos(pu) != pu; };
        for (int q = i; q <= j; ++q) {
            if (mapPos(q) == q) continue;
            if (!ipAgent<SOFT>(q, mapPos, skipTail, mv.dV)) return false;
        }
        return true;
    }

    template<bool SOFT>
    inline bool evalMove(const MoveP& m, Mv& mv) {
        if (m.kind == 3) return evalBlock<SOFT>(m.i, m.L, m.j, m.rev, mv);
        if (m.kind == 2) return evalSwap<SOFT>(m.i, m.j, mv);
        return evalReverse<SOFT>(m.i, m.j, mv);
    }

    template<class MapFn>
    void applyMapped(int lo, int hi, MapFn mapPos, const Mv& mv) {
        for (int q = lo; q <= hi; ++q) tmpv[mapPos(q) - lo] = perm[q];
        for (int q = lo; q <= hi; ++q) {
            perm[q] = tmpv[q - lo];
            pos[perm[q]] = q;
        }
        G3 += mv.dG3;
        E3 += mv.dE3;
        Pc += mv.dP;
        if (lo + 1 < dirty) dirty = lo + 1;
#ifdef SELFCHECK
        selfCheck(lo, hi, mv);
#endif
    }

    void applyMove(const MoveP& m, const Mv& mv) {
        if (m.kind == 3) {
            int lo = min(m.i, m.j), hi = max(m.i + m.L - 1, m.j + m.L - 1);
            applyMapped(lo, hi, [m](int q) { return mapBlock(q, m.i, m.L, m.j, m.rev); }, mv);
        } else if (m.kind == 2) {
            applyMapped(m.i, m.j, [m](int q) { return q == m.i ? m.j : q == m.j ? m.i : q; }, mv);
        } else {
            applyMapped(m.i, m.j, [m](int q) { return (q >= m.i && q <= m.j) ? (m.i + m.j - q) : q; }, mv);
        }
    }

    bool genMove(MoveP& m) {
        if (n < 2) return false;
        uint32_t r = rng.below(1000);
        m.rev = false;
        m.L = 1;
        if (nbOn && r < P_NB) {
            // Neighbour-guided move. A random agent a should get one of its best arcs
            // (a -> c or c -> a). The arc is realised either by relocating one of the two
            // agents next to the other or by swapping it into place. The move is then
            // evaluated like any other, so cost, budget and constraints are respected.
            m.kind = 3;
            int p = rng.below(n), a = perm[p];
            bool fwd = (rng.next() & 1) != 0;
            int c = fwd ? nbS[(size_t)a * nbk + rng.below(nbk)] : nbP[(size_t)a * nbk + rng.below(nbk)];
            if (c == a) return false;
            int pc = pos[c];
            if (fwd) {
                if (pc == p + 1 || p + 1 >= n) return false;
                if (rng.next() & 1) {
                    m.i = pc;
                    m.j = (pc > p) ? p + 1 : p;
                    return m.i != m.j;
                }
                m.kind = 2;
                m.i = p + 1;
                m.j = pc;
            } else {
                if (pc == p - 1) return false;
                if (rng.next() & 1) {
                    m.i = p;
                    m.j = (pc > p) ? pc : pc + 1;
                    return m.i != m.j;
                }
                m.kind = 2;
                m.i = p;
                m.j = pc + 1;
                if (m.j >= n || m.j == p) return false;
            }
            if (m.i > m.j) swap(m.i, m.j);
            return true;
        }
        // the remaining moves keep their relative proportions
        const uint32_t rem = 1000u - (nbOn ? (uint32_t)P_NB : 0u);
        const uint32_t pAdj = rem * P_ADJ / 1000, pSwap = rem * P_SWAP / 1000, pSeg = rem * P_SEG / 1000;
        r = rng.below(rem);
        if (r < pAdj) {
            m.kind = 3;
            m.i = rng.below(n);
            m.j = m.i + ((rng.next() & 1) ? 1 : -1);
            return m.j >= 0 && m.j < n;
        }
        if (r < pAdj + pSwap) {
            m.kind = 2;
            m.i = rng.below(n);
            m.j = rng.below(n);
            if (m.i == m.j) return false;
            if (m.i > m.j) swap(m.i, m.j);
            return true;
        }
        if (r < pAdj + pSwap + pSeg) {
            m.kind = 3;
            uint32_t x = rng.below(10);
            m.L = (x < 6) ? 1 : (x < 8) ? 2 : 3;
            if (m.L > n) m.L = n;
            m.i = rng.below(n - m.L + 1);
            m.j = rng.below(n - m.L + 1);
            if (m.j == m.i) return false;
            m.rev = (m.L >= 2) && (rng.below(3) == 0);
            return true;
        }
        m.kind = 4;
        int maxLen = min(n, MAXREV);
        int len = 2 + (int)rng.below(maxLen - 1);
        m.i = rng.below(n - len + 1);
        m.j = m.i + len - 1;
        return true;
    }

    // ---------------- neighbour lists for the guided moves ----------------
    // Arc weight of (a, c) in gain points: S[a][c] - 0.002 * (Q + G) * R[a][c]
    // (see the exchange rates in NOTES.md). To stay in integers everything is scaled by
    // 500000:  w = S3 * 500000 - R3 * (Q3 + G3).
    bool nbOn = false;
    int nbk = NBK;
    double nbNext = 0;
    vector<int16_t> nbS, nbP;  // n x nbk: best successors / predecessors of every agent

    void buildNeighbors() {
        long long tot = Q3 + G3;
        nbS.assign((size_t)n * nbk, 0);
        nbP.assign((size_t)n * nbk, 0);
        vector<long long> w(n);
        vector<int> idx(n);
        auto byWeight = [&w](int x, int y) { return w[x] > w[y]; };
        for (int a = 0; a < n; ++a) {
            const int32_t* Sr = &Sm[(size_t)a * n];
            const int16_t* Rr = &Rm[(size_t)a * n];
            for (int b = 0; b < n; ++b) {
                w[b] = (long long)Sr[b] * 500000 - (long long)Rr[b] * tot;
                idx[b] = b;
            }
            w[a] = numeric_limits<long long>::min();
            partial_sort(idx.begin(), idx.begin() + nbk, idx.end(), byWeight);
            for (int k = 0; k < nbk; ++k) nbS[(size_t)a * nbk + k] = (int16_t)idx[k];
        }
        for (int a = 0; a < n; ++a) {
            for (int b = 0; b < n; ++b) {
                w[b] = S3(b, a) * 500000 - R3(b, a) * tot;
                idx[b] = b;
            }
            w[a] = numeric_limits<long long>::min();
            partial_sort(idx.begin(), idx.begin() + nbk, idx.end(), byWeight);
            for (int k = 0; k < nbk; ++k) nbP[(size_t)a * nbk + k] = (int16_t)idx[k];
        }
    }

    // ---------------- self check (debug builds only) ----------------
    void selfCheck(int lo, int hi, const Mv& mv) const {
        long long g3, e3;
        computeArcs(perm, g3, e3);
        long long pc = computePc(perm), v = computeV(perm);
        if (g3 != G3 || e3 != E3 || pc != Pc || v != Vcur) {
            fprintf(stderr, "SELFCHECK MISMATCH: G %lld/%lld E %lld/%lld P %lld/%lld V %lld/%lld\n", (long long)G3,
                    g3, (long long)E3, e3, (long long)Pc, pc, (long long)Vcur, v);
            fprintf(stderr, "  move touched positions [%d,%d]: dG3=%lld dE3=%lld dP=%lld dV=%lld\n", lo, hi, mv.dG3,
                    mv.dE3, mv.dP, mv.dV);
            fprintf(stderr, "  order now:");
            for (int k = 0; k < n; ++k) fprintf(stderr, " %d", perm[k] + 1);
            fprintf(stderr, "\n  intervals:");
            for (int k = 0; k < n; ++k) fprintf(stderr, " %d:[%d,%d]", perm[k] + 1, LO[perm[k]] + 1, HI[perm[k]] + 1);
            fprintf(stderr, "\n");
            abort();
        }
        if (Vcur == 0 && curCost() > Bv) {
            fprintf(stderr, "SELFCHECK: feasible-marker on an over-budget order\n");
            abort();
        }
        // lazily maintained prefix sums
        long long so = 0, sp = 0;
        for (int k = 0; k <= n; ++k) {
            if (so != preO[k] || sp != prePin[k]) {
                if (k < dirty) {
                    fprintf(stderr, "SELFCHECK MISMATCH: prefix sums at %d\n", k);
                    abort();
                }
                break;
            }
            if (k < n) { so += O[perm[k]]; sp += PIN[perm[k]]; }
        }
    }

    // ---------------- annealing ----------------
    // mode 0: maximise F, every constraint is hard (the current order must be valid)
    // mode 1: minimise interval+precedence violations only
    // mode 2: minimise the budget overflow, intervals+precedence are hard
    // mode 3: minimise violations + WB_SOFT * overflow/B, everything soft
    // mode 4: maximise F - penalty * (violations + overflow), everything soft. Used to
    //         repair a very good but invalid starting order; from the moment the order
    //         becomes valid the temperature is frozen to T1 and it behaves like mode 0,
    //         always keeping the best valid order seen.
    // tS0/tE0: the time span the temperature schedule refers to (defaults to this call),
    //          so that a run can be stopped and continued without restarting the cooling.
    // modes 1-3 return as soon as the current order is valid.
    void anneal(int mode, double tEnd, double T0, double T1, double tS0 = -1.0, double tE0 = -1.0) {
        if (n < 2) return;
        double tBeg = nowSec();
        if (tEnd <= tBeg) return;
        double tS = (tS0 < 0) ? tBeg : tS0, tE = (tE0 < 0) ? tEnd : tE0;
        double lnR = log(T1 / T0);
        double T = T0;
        const double invB = 1.0 / (double)Bv;
        const bool softIP = (mode == 1 || mode == 3 || mode == 4);
        const double lambda = 1000.0 * medF;  // mode 4: one violation costs 1000 typical changes of F
        bool frozen = (mode == 4 && Vcur == 0 && curCost() <= Bv);
        long long it = 0;
        MoveP m;
        Mv mv;
        nbOn = (mode == 0);
        if (nbOn) {
            nbk = min(NBK, n - 1);
            buildNeighbors();
            nbNext = tBeg + 0.7;
        }
        for (;;) {
            if ((++it & 127) == 0) {
                double t = nowSec();
                if (t >= tEnd) break;
                T = frozen ? T1 : T0 * exp(lnR * (t - tS) / (tE - tS));
                if (nbOn && t >= nbNext) {  // the risk/gain exchange rate moved: refresh
                    buildNeighbors();
                    nbNext = t + 0.7;
                }
            }
            ++g_iters;
            if (!genMove(m)) continue;
            bool ok = softIP ? evalMove<true>(m, mv) : evalMove<false>(m, mv);
            if (!ok) continue;
            long long newCost = baseCost + Pc + mv.dP;
            double d;
            if (mode == 0) {
                if (newCost > Bv) continue;
                d = dFof(mv, newCost);
            } else if (mode == 1) {
                d = -(double)mv.dV;
            } else {
                double o0 = (double)max(0LL, curCost() - Bv) * invB;
                double o1 = (double)max(0LL, newCost - Bv) * invB;
                if (mode == 4) {
                    d = dFof(mv, newCost) - lambda * ((double)mv.dV + (o1 - o0));
                } else {
                    d = -(o1 - o0);
                    if (mode == 3) d -= (double)mv.dV;
                }
            }
            if (d < 0 && rng.uni() >= exp(d / T)) continue;
            applyMove(m, mv);
            ++g_moves;
            if (softIP) Vcur += mv.dV;
            if (mode == 0 || mode == 4) {
                if (mode == 4 && !(Vcur == 0 && curCost() <= Bv)) continue;  // not valid: nothing to record
                if (mode == 4) frozen = true;
                double f = curF();
                if (f > bestF) {
                    bestF = f;
                    bestPerm = perm;
                }
            } else if (Vcur == 0 && curCost() <= Bv) {
                return;
            }
        }
        nbOn = false;
    }

    // Bring a very good but invalid order (the assignment construction) into the valid
    // region with as little loss in F as possible: hot enough to get unstuck, cold
    // enough to keep the good arcs. Returns true if the current order is valid.
    bool repairFrom(double tEnd) {
        const double Thot = 500.0 * medF, Tcold = 0.2 * medF;
        while (nowSec() < tEnd) {
            if (Vcur == 0 && curCost() <= Bv) return true;
            anneal(4, min(tEnd, nowSec() + 0.12), Thot, Tcold);
        }
        return Vcur == 0 && curCost() <= Bv;
    }

    // temperatures (and the scale of F) from random moves
    // medF     : median |change of F| of a random move
    // costShare: how much of that is due to the token cost (0 = cost is irrelevant)
    void calibrate(int mode, double& T0, double& T1, double* medF = nullptr, double* costShare = nullptr) {
        vector<double> ds, arc, cst;
        int cnt = min(3000, 100 + 12 * n);
        int soft = (mode == 1 || mode == 3);
        const double invB = 1.0 / (double)Bv;
        double o0 = (double)max(0LL, curCost() - Bv) * invB;
        for (int s = 0, tries = 0; s < cnt && tries < 20 * cnt + 100; ++tries) {
            MoveP m;
            if (!genMove(m)) continue;
            Mv mv;
            bool ok = soft ? evalMove<true>(m, mv) : evalMove<false>(m, mv);
            if (!ok) continue;
            ++s;
            double d;
            if (mode == 0) {
                long long nc = baseCost + Pc + mv.dP;
                d = fabs(dFof(mv, nc));
                long long tot = Q3 + G3;
                arc.push_back((tot > 0 ? (double)llabs(mv.dG3) / (double)tot : 0.0) + 0.002e-3 * (double)llabs(mv.dE3));
                cst.push_back((double)llabs(mv.dP) * invB);
            } else if (mode == 1) {
                d = (double)llabs(mv.dV);
            } else {
                double o1 = (double)max(0LL, baseCost + Pc + mv.dP - Bv) * invB;
                d = fabs(o1 - o0);
                if (mode == 3) d = fabs(o1 - o0 + (double)mv.dV);
            }
            if (d > 0) ds.push_back(d);
        }
        if (ds.empty()) {
            T0 = 1e-3;
            T1 = 1e-6;
            if (medF) *medF = 1e-6;
            if (costShare) *costShare = 0.0;
            return;
        }
        sort(ds.begin(), ds.end());
        double med = ds[ds.size() / 2];
        if (med <= 0) med = 1e-12;
        if (medF) *medF = med;
        if (costShare) {
            sort(arc.begin(), arc.end());
            sort(cst.begin(), cst.end());
            double a = arc.empty() ? 0.0 : arc[arc.size() / 2], c = cst.empty() ? 0.0 : cst[cst.size() / 2];
            *costShare = (a + c > 0) ? c / (a + c) : 0.0;
        }
        double k0 = CT0, k1 = CT1;
        if (mode == 1) { k0 = 1.5; k1 = 0.02; }
        else if (mode == 2) { k0 = 1.0; k1 = 1e-4; }
        else if (mode == 3) { k0 = 1.5; k1 = 1e-4; }
        T0 = med * k0;
        T1 = med * k1;
    }

    // ---------------- constructive orders ----------------
    bool ratioSmaller(int x, int y) const {  // ascending O / p_in
        long long lhs = (long long)O[x] * PIN[y], rhs = (long long)O[y] * PIN[x];
        if (lhs != rhs) return lhs < rhs;
        return x < y;
    }
    vector<int> ratioSorted() const {  // the cheapest order without constraints
        vector<int> idx(n);
        for (int a = 0; a < n; ++a) idx[a] = a;
        sort(idx.begin(), idx.end(), [&](int x, int y) { return ratioSmaller(x, y); });
        return idx;
    }

    // forward: earliest deadline first among agents whose predecessors are placed
    bool greedyForward(vector<int>& ord, bool randomized) {
        ord.clear();
        ord.reserve(n);
        vector<char> placed(n, 0);
        vector<int> rem(n);
        for (int a = 0; a < n; ++a) rem[a] = inSt[a + 1] - inSt[a];
        for (int k = 0; k < n; ++k) {
            int best = -1, ties = 0;
            for (int a = 0; a < n; ++a) {
                if (placed[a] || rem[a] != 0 || Lp[a] > k) continue;
                if (best < 0 || Rp[a] < Rp[best]) {
                    best = a;
                    ties = 1;
                } else if (Rp[a] == Rp[best]) {
                    ++ties;
                    bool take = randomized ? (rng.below(ties) == 0) : ratioSmaller(a, best);
                    if (take) best = a;
                }
            }
            if (best < 0) return false;
            ord.push_back(best);
            placed[best] = 1;
            for (int e = outSt[best]; e < outSt[best + 1]; ++e) --rem[outLs[e]];
        }
        return true;
    }
    // backward: latest release first among agents whose successors are placed
    bool greedyBackward(vector<int>& ord, bool randomized) {
        ord.assign(n, -1);
        vector<char> placed(n, 0);
        vector<int> rem(n);
        for (int a = 0; a < n; ++a) rem[a] = outSt[a + 1] - outSt[a];
        for (int k = n - 1; k >= 0; --k) {
            int best = -1, ties = 0;
            for (int a = 0; a < n; ++a) {
                if (placed[a] || rem[a] != 0 || Rp[a] < k) continue;
                if (best < 0 || Lp[a] > Lp[best]) {
                    best = a;
                    ties = 1;
                } else if (Lp[a] == Lp[best]) {
                    ++ties;
                    bool take = randomized ? (rng.below(ties) == 0) : !ratioSmaller(a, best);
                    if (take) best = a;
                }
            }
            if (best < 0) return false;
            ord[k] = best;
            placed[best] = 1;
            for (int e = inSt[best]; e < inSt[best + 1]; ++e) --rem[inLs[e]];
        }
        return true;
    }

    // ---------------- final local search: best single-agent relocation, repeated ----------------
    void polish(double tEnd) {
        if (n < 2) return;
        for (;;) {
            if (nowSec() >= tEnd) return;
            double bestD = 1e-12;
            MoveP bm;
            Mv bmv;
            bool found = false;
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    if (j == i) continue;
                    Mv mv;
                    if (!evalBlock<false>(i, 1, j, false, mv)) continue;
                    long long nc = baseCost + Pc + mv.dP;
                    if (nc > Bv) continue;
                    double d = dFof(mv, nc);
                    if (d > bestD) {
                        bestD = d;
                        bm.kind = 3;
                        bm.i = i;
                        bm.j = j;
                        bm.L = 1;
                        bm.rev = false;
                        bmv = mv;
                        found = true;
                    }
                }
                if ((i & 15) == 15 && nowSec() >= tEnd) break;
            }
            if (!found) return;
            applyMove(bm, bmv);
            double f = curF();
            if (f > bestF) {
                bestF = f;
                bestPerm = perm;
            }
        }
    }

    double points(const vector<int>& ord) const {
        long long g3, e3;
        computeArcs(ord, g3, e3);
        double Q = (double)Q3 * 1e-3, G = (double)g3 * 1e-3, E = (double)e3 * 1e-3;
        double U = Q + 100.0 * (n - 1);
        double quality = (U == 0) ? 1.0 : (Q + G) / U;
        return 100.0 * quality * exp(-(double)costOf(ord) / (double)Bv) * exp(-0.002 * E);
    }

    // ---------------- exact search for tiny instances ----------------
    // Depth-first enumeration of every valid order. Used for n <= EXACT_N only
    // (at most EXACT_N! orders), which makes the tiny tests provably optimal.
    int exUsed = 0, exLast = -1;
    long long exG3 = 0, exE3 = 0, exCost = 0, exCum = 0;
    double exBestF = -1e300;
    vector<int> exCur, exBest;
    void exDfs(int k) {
        if (k == n) {
            double f;
            if (Q3 + exG3 > 0) f = log((double)(Q3 + exG3) * 1e-3) - (double)exCost / (double)Bv - 0.002e-3 * (double)exE3;
            else f = -1e6 - (double)exCost / (double)Bv - 0.002e-3 * (double)exE3;
            if (f > exBestF) {
                exBestF = f;
                exBest = exCur;
            }
            return;
        }
        for (int a = 0; a < n; ++a) {
            if (exUsed >> a & 1) continue;
            if (k < LO[a] || k > HI[a]) continue;
            bool ok = true;
            for (int e = inSt[a]; e < inSt[a + 1]; ++e)
                if (!(exUsed >> inLs[e] & 1)) { ok = false; break; }
            if (!ok) continue;
            long long c = exCost + PIN[a] * (L0 + exCum) + (long long)POUT[a] * O[a];
            if (c > Bv) continue;  // cost only grows with the depth
            long long g = exG3, e = exE3;
            if (k > 0) {
                g += S3(exLast, a);
                e += R3(exLast, a);
            }
            int savedLast = exLast;
            exUsed |= 1 << a;
            exLast = a;
            exCur[k] = a;
            exG3 = g;
            exE3 = e;
            exCost = c;
            exCum += O[a];
            exDfs(k + 1);
            exCum -= O[a];
            exCost -= PIN[a] * (L0 + exCum) + (long long)POUT[a] * O[a];
            exG3 -= (k > 0) ? S3(savedLast, a) : 0;
            exE3 -= (k > 0) ? R3(savedLast, a) : 0;
            exLast = savedLast;
            exUsed &= ~(1 << a);
        }
    }
    bool exactSmall(vector<int>& best) {
        exCur.assign(n, 0);
        exBest.clear();
        exDfs(0);
        if (exBest.empty()) return false;
        best = exBest;
        return validate(best);
    }

    // ---------------- driver ----------------
    vector<int> solve() {
        if (n == 1) return vector<int>(1, 0);
        const double Tb = TIME_BUDGET;
        propagate();

        vector<int> ident(n);
        for (int a = 0; a < n; ++a) ident[a] = a;
        if (n <= EXACT_N) {
            vector<int> best;
            if (exactSmall(best)) return best;
        }
        vector<int> gF, gB, sorted = ratioSorted();
        bool okF = greedyForward(gF, false), okB = greedyBackward(gB, false);
        vector<int> feasibleStart;
        bool have = false;
        [[maybe_unused]] const char* stageName = "greedy";
        auto consider = [&](const vector<int>& c) {
            if (!have && validate(c)) {
                feasibleStart = c;
                have = true;
            }
        };
        consider(sorted);
        if (okB) consider(gB);
        if (okF) consider(gF);
        consider(ident);
        bestPerm.clear();

        // feasible for intervals + precedence but over the budget: push the cost down
        auto stageB = [&](double deadline) {
            double T0, T1;
            calibrate(2, T0, T1);
            anneal(2, min(nowSec() + 0.25 * Tb, deadline), T0, T1);
        };
        if (!have) {
            const vector<int>* ipOk = nullptr;
            if (okF && computeV(gF) == 0) ipOk = &gF;
            else if (okB && computeV(gB) == 0) ipOk = &gB;
            else if (computeV(sorted) == 0) ipOk = &sorted;
            if (ipOk) {
                setPerm(*ipOk);
                stageB(0.6 * Tb);
                if (curCost() <= Bv) {
                    feasibleStart = perm;
                    have = true;
                    stageName = "budget";
                }
            }
        }

        // stage A: intervals + precedence by penalty annealing
        double dlA = 0.55 * Tb;
        while (!have && nowSec() < dlA) {
            vector<int> rnd = ident;
            for (int a = n - 1; a > 0; --a) swap(rnd[a], rnd[rng.below(a + 1)]);
            vector<int> start = ident;
            long long bestV = computeV(start);
            vector<int> cands[3];
            cands[0] = sorted;
            if (okF) cands[0] = gF;
            cands[1] = rnd;
            cands[2] = okB ? gB : ident;
            for (const vector<int>& c : cands) {
                long long v = computeV(c);
                if (v < bestV) {
                    bestV = v;
                    start = c;
                }
            }
            setPerm(start);
            double T0, T1;
            calibrate(1, T0, T1);
            anneal(1, min(nowSec() + 0.15 * Tb, dlA), T0, T1);
            if (Vcur == 0) {
                if (curCost() <= Bv) {
                    feasibleStart = perm;
                    have = true;
                    stageName = "penalty";
                } else {
                    stageB(0.8 * Tb);
                    if (curCost() <= Bv) {
                        feasibleStart = perm;
                        have = true;
                        stageName = "penalty+budget";
                    }
                }
            }
        }

        // stage A2: everything soft
        if (!have) {
            setPerm(ident);
            double T0, T1;
            calibrate(3, T0, T1);
            anneal(3, Tb * 0.99, T0, T1);
            if (Vcur == 0 && curCost() <= Bv) {
                feasibleStart = perm;
                have = true;
                stageName = "all-soft";
            }
        }

        vector<int> result;
        if (have) {
            setPerm(feasibleStart);  // re-validated below before it is trusted
            if (!validate(perm)) {
                have = false;
                feasibleStart.clear();
            }
        }
        if (have) {
            bestF = curF();
            bestPerm = perm;
#ifdef VERBOSE
            fprintf(stderr, "start points=%.6f cost=%lld / %lld\n", points(perm), curCost(), Bv);
#endif
            double T0, T1;
            calibrate(0, T0, T1);
            anneal(0, Tb * 0.975, T0, T1);
            setPerm(bestPerm);
            polish(Tb * 0.995);
            if (!bestPerm.empty() && validate(bestPerm)) result = bestPerm;
            else if (validate(feasibleStart)) result = feasibleStart;
        } else {
            // last resort: randomised greedy until something valid shows up
            while (nowSec() < Tb * 0.995) {
                vector<int> c;
                bool ok = (rng.next() & 1) ? greedyForward(c, true) : greedyBackward(c, true);
                if (ok && validate(c)) {
                    result = c;
                    break;
                }
            }
            if (result.empty()) {
                // nothing valid found: emit the least violated complete order we have
                // (fewest interval/precedence violations, then smallest budget overflow)
                bool havePick = false;
                long long bestV = 0, bestOvf = 0;
                vector<int> pick = ident;
                for (const vector<int>* c : {&gB, &gF, &sorted, &ident}) {
                    if ((int)c->size() != n) continue;
                    long long v = computeV(*c), ovf = max(0LL, costOf(*c) - Bv);
                    if (!havePick || v < bestV || (v == bestV && ovf < bestOvf)) {
                        havePick = true;
                        bestV = v;
                        bestOvf = ovf;
                        pick = *c;
                    }
                }
                result = pick;
            }
        }
#ifdef VERBOSE
        {
            bool ok = validate(result);
            fprintf(stderr, "valid=%d points=%.6f cost=%lld / %lld  stage=%s moves=%lld iters=%lld time=%.3f\n",
                    (int)ok, ok ? points(result) : 0.0, ok ? costOf(result) : -1LL, ok ? Bv : -1LL, stageName, g_moves,
                    g_iters, nowSec());
        }
#endif
        if (result.empty()) result = ident;
        return result;
    }
};

int main() {
    g_start = chrono::steady_clock::now();
    loadInput();
    Solver s;
    s.n = (int)readInt();
    s.L0 = readInt();
    s.Bv = readInt();
    int n = s.n;
    s.O.assign(n, 0);
    s.PIN.assign(n, 0);
    s.POUT.assign(n, 0);
    for (int i = 0; i < n; ++i) {
        s.Q3 += readReal3();
        s.O[i] = (int)readInt();
        s.PIN[i] = (int)readInt();
        s.POUT[i] = (int)readInt();
    }
    s.Sm.assign((size_t)n * n, 0);
    s.Rm.assign((size_t)n * n, 0);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) s.Sm[(size_t)i * n + j] = (int32_t)readReal3();
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) s.Rm[(size_t)i * n + j] = (int16_t)readReal3();
    int M = (int)readInt();
    vector<pair<int, int>> edges(M);
    for (auto& e : edges) {
        e.first = (int)readInt() - 1;
        e.second = (int)readInt() - 1;
    }
    s.LO.assign(n, 0);
    s.HI.assign(n, 0);
    for (int i = 0; i < n; ++i) {
        s.LO[i] = (int)readInt() - 1;
        s.HI[i] = (int)readInt() - 1;
    }
    s.build(edges);

    vector<int> ans = s.solve();
    string out;
    out.reserve(ans.size() * 4 + 2);
    for (int k = 0; k < (int)ans.size(); ++k) {
        if (k) out += ' ';
        out += to_string(ans[k] + 1);
    }
    out += '\n';
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}
