#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

struct Key
{
    unsigned long long a = 0, b = 0;
    bool operator==(const Key &o) const { return a == o.a && b == o.b; }
    bool operator<(const Key &o) const { return a < o.a || (a == o.a && b < o.b); }
};

struct KeyHash
{
    size_t operator()(const Key &k) const
    {
        unsigned long long h = k.a * 1000003ULL;
        h ^= k.b + 0x9e3779b97f4a7c15ULL + (k.a << 6) + (k.a >> 2);
        return (size_t)h;
    }
};

static int H = 0, W = 0;

static Key encodePos(const vector<int> &pos, int bits)
{
    unsigned __int128 e = 0;
    for (size_t i = 0; i < pos.size(); i++)
        e |= (unsigned __int128)pos[i] << (i * bits);
    Key k;
    k.a = (unsigned long long)e;
    k.b = (unsigned long long)(e >> 64);
    return k;
}

static void decodePos(Key k, int n, int bits, vector<int> &out)
{
    unsigned __int128 e = ((unsigned __int128)k.b << 64) | k.a;
    unsigned __int128 m = ((unsigned __int128)1 << bits) - 1;
    out.resize(n);
    for (int i = 0; i < n; i++)
        out[i] = (int)((e >> (i * bits)) & m);
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    vector<vector<string>> regions;
    vector<string> cur;
    string line;
    while (getline(cin, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
        {
            if (!cur.empty())
            {
                regions.push_back(cur);
                cur.clear();
            }
        }
        else
            cur.push_back(line);
    }
    if (!cur.empty())
        regions.push_back(cur);

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    __int128 product = 1;

    for (size_t ri = 0; ri < regions.size(); ri++)
    {
        vector<string> &g = regions[ri];
        H = (int)g.size();
        W = (int)g[0].size();

        int bits = 0;
        while ((1LL << bits) < max(2, H * W))
            bits++;

        vector<int> start, shelters;
        for (int r = 0; r < H; r++)
            for (int c = 0; c < W; c++)
            {
                int id = r * W + c;
                if (g[r][c] == '@')
                    start.push_back(id);
                else if (g[r][c] == 'S')
                    shelters.push_back(id);
            }

        sort(start.begin(), start.end());
        int R = (int)start.size();

        // heuristic: BFS distance from every cell to the nearest shelter
        vector<int> hcell(H * W, -1);
        {
            queue<int> q;
            for (int s : shelters)
            {
                hcell[s] = 0;
                q.push(s);
            }
            while (!q.empty())
            {
                int id = q.front();
                q.pop();
                int r = id / W, c = id % W;
                for (int t = 0; t < 4; t++)
                {
                    int nr = r + dr[t], nc = c + dc[t];
                    if (nr < 0 || nr >= H || nc < 0 || nc >= W || g[nr][nc] == '#')
                        continue;
                    int nid = nr * W + nc;
                    if (hcell[nid] < 0)
                    {
                        hcell[nid] = hcell[id] + 1;
                        q.push(nid);
                    }
                }
            }
        }

        vector<int> pos, hpos;
        auto heur = [&](const Key &k) -> int
        {
            decodePos(k, R, bits, hpos);
            int h = 0;
            for (int p : hpos)
                h = max(h, hcell[p]);
            return h;
        };

        auto isGoal = [&](const Key &k) -> bool
        {
            decodePos(k, R, bits, hpos);
            for (int p : hpos)
                if (hcell[p] != 0)
                    return false;
            return true;
        };

        Key startKey = encodePos(start, bits);

        using Node = pair<int, pair<int, Key>>; // f, (g, state)
        priority_queue<Node, vector<Node>, greater<Node>> pq;
        unordered_map<Key, int, KeyHash> best;
        best.reserve(1 << 20);

        best[startKey] = 0;
        pq.push({heur(startKey), {0, startKey}});

        int answer = -1;
        vector<int> np;

        while (!pq.empty())
        {
            auto top = pq.top();
            pq.pop();
            int f = top.first;
            int gg = top.second.first;
            Key k = top.second.second;

            auto it = best.find(k);
            if (it == best.end() || it->second != gg)
                continue;

            if (isGoal(k))
            {
                answer = gg;
                break;
            }

            decodePos(k, R, bits, pos);

            for (int t = 0; t < 4; t++)
            {
                np.resize(R);
                for (int i = 0; i < R; i++)
                {
                    int r = pos[i] / W, c = pos[i] % W;
                    int nr = r + dr[t], nc = c + dc[t];
                    if (nr >= 0 && nr < H && nc >= 0 && nc < W && g[nr][nc] != '#')
                        np[i] = nr * W + nc;
                    else
                        np[i] = pos[i];
                }
                sort(np.begin(), np.end());

                bool dup = false;
                for (int i = 1; i < R; i++)
                    if (np[i] == np[i - 1])
                        dup = true;
                if (dup)
                    continue;

                Key nk = encodePos(np, bits);
                int ng = gg + 1;
                auto jt = best.find(nk);
                if (jt == best.end() || ng < jt->second)
                {
                    best[nk] = ng;
                    pq.push({ng + heur(nk), {ng, nk}});
                }
            }
            (void)f;
        }

        cout << "region " << ri + 1 << ": robots=" << R
             << " states=" << best.size()
             << " min instructions=" << answer << "\n";

        product *= (__int128)answer;
    }

    auto print128 = [](__int128 x)
    {
        if (x == 0)
        {
            cout << 0;
            return;
        }
        if (x < 0)
        {
            cout << '-';
            x = -x;
        }
        string s;
        while (x)
        {
            s += char('0' + (int)(x % 10));
            x /= 10;
        }
        reverse(s.begin(), s.end());
        cout << s;
    };

    cout << "product: ";
    print128(product);
    cout << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
