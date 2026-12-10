#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

static const int INF = 1000000000;

// Hungarian algorithm: minimum cost assignment of rows to distinct columns.
// Requires rows <= cols.
static long long hungarian(const vector<vector<int>> &a)
{
    int n = (int)a.size();
    if (n == 0)
        return 0;
    int m = (int)a[0].size();

    vector<int> u(n + 1), v(m + 1), p(m + 1), way(m + 1);

    for (int i = 1; i <= n; i++)
    {
        p[0] = i;
        int j0 = 0;
        vector<int> minv(m + 1, INF);
        vector<char> used(m + 1, false);

        do
        {
            used[j0] = true;
            int i0 = p[j0], delta = INF, j1 = 0;
            for (int j = 1; j <= m; j++)
            {
                if (used[j])
                    continue;
                int cur = a[i0 - 1][j - 1] - u[i0] - v[j];
                if (cur < minv[j])
                {
                    minv[j] = cur;
                    way[j] = j0;
                }
                if (minv[j] < delta)
                {
                    delta = minv[j];
                    j1 = j;
                }
            }
            for (int j = 0; j <= m; j++)
            {
                if (used[j])
                {
                    u[p[j]] += delta;
                    v[j] -= delta;
                }
                else
                {
                    minv[j] -= delta;
                }
            }
            j0 = j1;
        } while (p[j0] != 0);

        do
        {
            int j1 = way[j0];
            p[j0] = p[j1];
            j0 = j1;
        } while (j0);
    }

    long long cost = 0;
    for (int j = 1; j <= m; j++)
        if (p[j] != 0)
            cost += a[p[j] - 1][j - 1];
    return cost;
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
        {
            cur.push_back(line);
        }
    }
    if (!cur.empty())
        regions.push_back(cur);

    __int128 product = 1;
    int regionIndex = 0;

    for (auto &g : regions)
    {
        regionIndex++;
        int rows = (int)g.size();
        int cols = (int)g[0].size();

        vector<pair<int, int>> robots, shelters;
        for (int r = 0; r < rows; r++)
            for (int c = 0; c < cols; c++)
            {
                if (g[r][c] == '@')
                    robots.push_back({r, c});
                else if (g[r][c] == 'S')
                    shelters.push_back({r, c});
            }

        int R = (int)robots.size();
        int S = (int)shelters.size();

        vector<vector<int>> dist(R, vector<int>(S, INF));

        const int dr[4] = {-1, 1, 0, 0};
        const int dc[4] = {0, 0, -1, 1};

        for (int i = 0; i < R; i++)
        {
            vector<vector<int>> d(rows, vector<int>(cols, -1));
            queue<pair<int, int>> q;
            d[robots[i].first][robots[i].second] = 0;
            q.push(robots[i]);

            while (!q.empty())
            {
                auto [r, c] = q.front();
                q.pop();
                for (int k = 0; k < 4; k++)
                {
                    int nr = r + dr[k], nc = c + dc[k];
                    if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                        continue;
                    if (g[nr][nc] == '#')
                        continue;
                    if (d[nr][nc] != -1)
                        continue;
                    d[nr][nc] = d[r][c] + 1;
                    q.push({nr, nc});
                }
            }

            for (int j = 0; j < S; j++)
            {
                int rr = shelters[j].first, cc = shelters[j].second;
                if (d[rr][cc] != -1)
                    dist[i][j] = d[rr][cc];
            }
        }

        // Hungarian wants rows <= cols; transpose if needed
        long long best;
        if (R <= S)
        {
            best = hungarian(dist);
        }
        else
        {
            vector<vector<int>> t(S, vector<int>(R));
            for (int i = 0; i < R; i++)
                for (int j = 0; j < S; j++)
                    t[j][i] = dist[i][j];
            best = hungarian(t);
        }

        cout << "region " << regionIndex << ": robots=" << R << " shelters=" << S
             << " min instructions=" << best << "\n";

        product *= (__int128)best;
    }

    // print a possibly huge product
    auto print128 = [](__int128 x)
    {
        if (x == 0)
        {
            cout << 0;
            return;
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

    cout << "regions: " << regions.size() << "\n";
    cout << "product: ";
    print128(product);
    cout << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
