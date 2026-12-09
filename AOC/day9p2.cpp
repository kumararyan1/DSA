#include <iostream>
#include <vector>
#include <string>
#include <deque>
#include <array>
#include <cstdio>
#include <ctime>

using namespace std;

static const int U = 1, R = 2, D = 4, L = 8;
static const int dr[4] = {-1, 0, 1, 0};
static const int dc[4] = {0, 1, 0, -1};
static const int bit[4] = {U, R, D, L};

static int shapeMask(char c)
{
    switch (c)
    {
    case '|': return U | D;
    case '-': return L | R;
    case 'F': return D | R;
    case '7': return D | L;
    case 'L': return U | R;
    case 'J': return U | L;
    }
    return 0;
}

static char maskChar(int m)
{
    switch (m)
    {
    case (U | D): return '|';
    case (L | R): return '-';
    case (D | R): return 'F';
    case (D | L): return '7';
    case (U | R): return 'L';
    case (U | L): return 'J';
    }
    return '?';
}

static int timeOf(char c)
{
    switch (c)
    {
    case '|': return 2;
    case '-': return 3;
    case 'F': return 5;
    case '7': return 7;
    case 'L': return 11;
    case 'J': return 13;
    }
    return 0;
}

// ---------- solver state ----------
static int N = 0, E = 0;
static vector<int> eu, ev;
static vector<vector<pair<int, int>>> inc; // cell -> (edge, direction from cell)
static vector<signed char> est;             // 0 unknown, 1 on, -1 off
static vector<int> deg;
static int onEdges = 0;
static vector<int> par, sz;
static vector<int> etrail;
static vector<array<int, 3>> hist;          // {type, node, oldval}
static long long nodesVisited = 0;

static int findr(int x)
{
    while (par[x] != x)
        x = par[x];
    return x;
}

static void unite(int a, int b)
{
    a = findr(a);
    b = findr(b);
    if (a == b)
        return;
    if (sz[a] < sz[b])
        swap(a, b);
    hist.push_back({0, b, par[b]});
    par[b] = a;
    hist.push_back({1, a, sz[a]});
    sz[a] += sz[b];
}

static bool apply_on(int e)
{
    if (est[e] == 1)
        return true;
    if (est[e] == -1)
        return false;

    int u = eu[e], v = ev[e];
    if (deg[u] >= 2 || deg[v] >= 2)
        return false;

    bool same = (findr(u) == findr(v));
    // Closing a cycle is only legal as the very last edge of a spanning path.
    if (same && onEdges != N - 1)
        return false;

    est[e] = 1;
    etrail.push_back(e);
    deg[u]++;
    deg[v]++;
    onEdges++;
    if (!same)
        unite(u, v);
    return true;
}

static bool apply_off(int e)
{
    if (est[e] == -1)
        return true;
    if (est[e] == 1)
        return false;
    est[e] = -1;
    etrail.push_back(e);
    return true;
}

static void rollback(size_t esnap, size_t dsnap)
{
    while (etrail.size() > esnap)
    {
        int e = etrail.back();
        etrail.pop_back();
        if (est[e] == 1)
        {
            deg[eu[e]]--;
            deg[ev[e]]--;
            onEdges--;
        }
        est[e] = 0;
    }
    while (hist.size() > dsnap)
    {
        auto h = hist.back();
        hist.pop_back();
        if (h[0] == 0)
            par[h[1]] = h[2];
        else
            sz[h[1]] = h[2];
    }
}

static bool propagate(deque<int> &q)
{
    while (!q.empty())
    {
        int c = q.front();
        q.pop_front();

        int need = 2 - deg[c];
        if (need < 0)
            return false;

        int unk = 0;
        for (auto &pr : inc[c])
            if (est[pr.first] == 0)
                unk++;

        if (need > unk)
            return false;

        if (need == 0)
        {
            for (auto &pr : inc[c])
                if (est[pr.first] == 0)
                {
                    int e = pr.first;
                    if (!apply_off(e))
                        return false;
                    int o = (eu[e] == c) ? ev[e] : eu[e];
                    q.push_back(o);
                }
        }
        else if (need == unk)
        {
            for (auto &pr : inc[c])
                if (est[pr.first] == 0)
                {
                    int e = pr.first;
                    if (!apply_on(e))
                        return false;
                    int o = (eu[e] == c) ? ev[e] : eu[e];
                    q.push_back(o);
                    q.push_back(c);
                }
        }
    }
    return true;
}

static bool dfs()
{
    nodesVisited++;

    int pick = -1, bestUnk = 99;
    for (int i = 0; i < N; i++)
    {
        if (deg[i] >= 2)
            continue;
        int unk = 0;
        for (auto &pr : inc[i])
            if (est[pr.first] == 0)
                unk++;
        if (unk == 0)
            return false;
        if (unk < bestUnk)
        {
            bestUnk = unk;
            pick = i;
            if (unk == 1)
                break;
        }
    }

    if (pick < 0)
        return onEdges == N; // every cell has degree 2 => one cycle by construction

    int e = -1;
    for (auto &pr : inc[pick])
        if (est[pr.first] == 0)
        {
            e = pr.first;
            break;
        }
    if (e < 0)
        return false;

    int other = (eu[e] == pick) ? ev[e] : eu[e];

    // branch 1: this edge is ON
    {
        size_t es = etrail.size(), ds = hist.size();
        deque<int> q;
        if (apply_on(e))
        {
            q.push_back(pick);
            q.push_back(other);
            if (propagate(q) && dfs())
                return true;
        }
        rollback(es, ds);
    }

    // branch 2: this edge is OFF
    {
        size_t es = etrail.size(), ds = hist.size();
        deque<int> q;
        if (apply_off(e))
        {
            q.push_back(pick);
            q.push_back(other);
            if (propagate(q) && dfs())
                return true;
        }
        rollback(es, ds);
    }

    return false;
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    vector<string> g;
    string line;
    while (getline(cin, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty() && line.find_first_not_of(".#|-F7LJ") == string::npos)
            g.push_back(line);
    }

    if (g.empty())
    {
        cout << "no grid\n";
        return 0;
    }

    int rows = (int)g.size(), cols = (int)g[0].size();

    // ---- part 1 style propagation first (cheap, fixes many cells) ----
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++)
            {
                if (g[r][c] != '.')
                    continue;
                int definite = 0, possible = 0;
                for (int d = 0; d < 4; d++)
                {
                    int nr = r + dr[d], nc = c + dc[d];
                    if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                        continue;
                    char n = g[nr][nc];
                    if (n == '#')
                        continue;
                    if (n == '.')
                        possible |= bit[d];
                    else if (shapeMask(n) & bit[(d + 2) % 4])
                    {
                        definite |= bit[d];
                        possible |= bit[d];
                    }
                }
                int deduced = 0;
                if (__builtin_popcount((unsigned)definite) == 2)
                    deduced = definite;
                else if (__builtin_popcount((unsigned)possible) == 2)
                    deduced = possible;
                if (deduced)
                {
                    g[r][c] = maskChar(deduced);
                    changed = true;
                }
            }
    }

    // ---- build graph of non-obstruction cells ----
    vector<vector<int>> id(rows, vector<int>(cols, -1));
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            if (g[r][c] != '#')
            {
                id[r][c] = N++;
            }

    inc.assign(N, {});
    par.resize(N);
    sz.assign(N, 1);
    for (int i = 0; i < N; i++)
        par[i] = i;

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
        {
            if (g[r][c] == '#')
                continue;
            int u = id[r][c];
            for (int d = 0; d < 4; d++)
            {
                if (d != 1 && d != 2)
                    continue; // only add right (1) and down (2) so each edge once
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                    continue;
                if (g[nr][nc] == '#')
                    continue;
                int v = id[nr][nc];

                bool uAllow = (g[r][c] == '.') ? true : (shapeMask(g[r][c]) & bit[d]);
                bool vAllow = (g[nr][nc] == '.') ? true : (shapeMask(g[nr][nc]) & bit[(d + 2) % 4]);
                if (!uAllow || !vAllow)
                    continue;

                int e = E++;
                eu.push_back(u);
                ev.push_back(v);
                inc[u].push_back({e, d});
                inc[v].push_back({e, (d + 2) % 4});
            }
        }

    est.assign(E, 0);
    deg.assign(N, 0);

    // fixed tiles force their two edges immediately
    deque<int> q;
    for (int i = 0; i < N; i++)
        q.push_back(i);

    bool ok = propagate(q);
    if (ok)
        ok = dfs();

    if (!ok)
    {
        cout << "no single-loop completion found\n";
        return 0;
    }

    // rebuild characters from the chosen edges
    long long total = 0;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
        {
            if (g[r][c] == '#')
                continue;
            int u = id[r][c];
            int m = 0;
            for (auto &pr : inc[u])
                if (est[pr.first] == 1)
                    m |= bit[pr.second];
            char ch = maskChar(m);
            g[r][c] = ch;
            total += (long long)timeOf(ch) * (1 + r + 1000LL * c);
        }

    cout << "board: " << rows << " x " << cols << "\n";
    cout << "cells on loop: " << N << "\n";
    cout << "search nodes: " << nodesVisited << "\n";
    cout << "total print time: " << total << "\n";

#ifdef PRINT_BOARD
    for (auto &row : g)
        cout << row << "\n";
#endif

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
