#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <array>
#include <queue>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <climits>

using namespace std;

static const long long INF = (long long)4e18;

struct Room
{
    vector<string> rec;
    vector<string> mund;
};

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    vector<string> lines;
    string line;
    while (getline(cin, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        lines.push_back(line);
    }

    map<char, int> id;
    vector<char> nameOf;
    vector<Room> rooms;

    for (size_t i = 0; i < lines.size();)
    {
        if (lines[i].rfind("Room \"", 0) == 0)
        {
            size_t q = lines[i].find('"');
            if (q == string::npos || q + 1 >= lines[i].size())
            {
                i++;
                continue;
            }
            char nm = lines[i][q + 1];

            size_t j = i + 1;
            while (j < lines.size() && lines[j].find_first_not_of(" \t") == string::npos)
                j++;
            vector<string> rec;
            while (j < lines.size() && lines[j].find_first_not_of(" \t") != string::npos)
            {
                rec.push_back(lines[j]);
                j++;
            }
            while (j < lines.size() && lines[j].find_first_not_of(" \t") == string::npos)
                j++;
            vector<string> mund;
            while (j < lines.size() && lines[j].find_first_not_of(" \t") != string::npos)
            {
                mund.push_back(lines[j]);
                j++;
            }

            int idx = (int)rooms.size();
            id[nm] = idx;
            nameOf.push_back(nm);
            rooms.push_back({rec, mund});
            i = j;
        }
        else
        {
            i++;
        }
    }

    if (rooms.empty() || !id.count('T'))
    {
        cout << "room T not found\n";
        return 0;
    }

    int s = (int)rooms[0].mund.size();
    int m = s / 2;

    // doors: 0 = N (0,m), 1 = E (m,s-1), 2 = S (s-1,m), 3 = W (m,0)
    vector<int> DR = {0, m, s - 1, m};
    vector<int> DC = {m, s - 1, m, 0};

    int R = (int)rooms.size();
    const int LEVELS = 10; // f(c,0) .. f(c,9); f(T,9) is the final map

    // D[r][k][a][b]
    vector<vector<array<array<long long, 4>, 4>>> D(
        R, vector<array<array<long long, 4>, 4>>(LEVELS));

    // level 0: mundane room, BFS between doors
    for (int r = 0; r < R; r++)
    {
        const auto &g = rooms[r].mund;
        for (int a = 0; a < 4; a++)
            for (int b = 0; b < 4; b++)
                D[r][0][a][b] = INF;

        for (int a = 0; a < 4; a++)
        {
            int sr = DR[a], sc = DC[a];
            if (sr < 0 || sr >= s || sc < 0 || sc >= s || g[sr][sc] != '.')
                continue;

            vector<vector<int>> dist(s, vector<int>(s, -1));
            vector<pair<int, int>> q;
            dist[sr][sc] = 0;
            q.push_back({sr, sc});
            for (size_t h = 0; h < q.size(); h++)
            {
                int rr = q[h].first, cc = q[h].second;
                const int ddr[4] = {-1, 1, 0, 0};
                const int ddc[4] = {0, 0, -1, 1};
                for (int t = 0; t < 4; t++)
                {
                    int nr = rr + ddr[t], nc = cc + ddc[t];
                    if (nr < 0 || nr >= s || nc < 0 || nc >= s)
                        continue;
                    if (g[nr][nc] != '.' || dist[nr][nc] != -1)
                        continue;
                    dist[nr][nc] = dist[rr][cc] + 1;
                    q.push_back({nr, nc});
                }
            }
            for (int b = 0; b < 4; b++)
                if (dist[DR[b]][DC[b]] >= 0)
                    D[r][0][a][b] = dist[DR[b]][DC[b]];
        }
    }

    const int NV = s * s * 4;
    auto node = [&](int i, int j, int d)
    { return (i * s + j) * 4 + d; };

    for (int k = 1; k < LEVELS; k++)
    {
        for (int r = 0; r < R; r++)
        {
            for (int a = 0; a < 4; a++)
                for (int b = 0; b < 4; b++)
                    D[r][k][a][b] = INF;

            vector<vector<pair<int, long long>>> adj(NV);

            for (int i = 0; i < s; i++)
                for (int j = 0; j < s; j++)
                {
                    char ch = rooms[r].rec[i][j];
                    auto it = id.find(ch);
                    if (it == id.end())
                        continue;
                    int ci = it->second;

                    for (int a = 0; a < 4; a++)
                        for (int b = 0; b < 4; b++)
                        {
                            long long w = D[ci][k - 1][a][b];
                            if (w < INF)
                                adj[node(i, j, a)].push_back({node(i, j, b), w});
                        }

                    if (j + 1 < s)
                    {
                        int u = node(i, j, 1), v = node(i, j + 1, 3);
                        adj[u].push_back({v, 1});
                        adj[v].push_back({u, 1});
                    }
                    if (i + 1 < s)
                    {
                        int u = node(i, j, 2), v = node(i + 1, j, 0);
                        adj[u].push_back({v, 1});
                        adj[v].push_back({u, 1});
                    }
                }

            int bd[4] = {node(0, m, 0), node(m, s - 1, 1), node(s - 1, m, 2), node(m, 0, 3)};

            for (int a = 0; a < 4; a++)
            {
                vector<long long> dist(NV, INF);
                priority_queue<pair<long long, int>, vector<pair<long long, int>>, greater<pair<long long, int>>> pq;
                dist[bd[a]] = 0;
                pq.push({0, bd[a]});
                while (!pq.empty())
                {
                    auto [du, u] = pq.top();
                    pq.pop();
                    if (du != dist[u])
                        continue;
                    for (auto &e : adj[u])
                    {
                        int v = e.first;
                        long long w = e.second;
                        if (du + w < dist[v])
                        {
                            dist[v] = du + w;
                            pq.push({dist[v], v});
                        }
                    }
                }
                for (int b = 0; b < 4; b++)
                    D[r][k][a][b] = dist[bd[b]];
            }
        }
    }

    int T = id['T'];
    cout << D[T][LEVELS - 1][3][1] << "\n"; // W middle -> E middle

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
