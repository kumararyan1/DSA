#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <queue>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    unordered_map<long long, int> idx; // light ID -> internal index
    vector<long long> idOf;            // internal index -> light ID
    vector<vector<int>> adj;

    auto getNode = [&](long long id) -> int
    {
        auto it = idx.find(id);
        if (it != idx.end())
            return it->second;
        int i = (int)idOf.size();
        idx[id] = i;
        idOf.push_back(id);
        adj.push_back({});
        return i;
    };

    string line;
    while (getline(cin, line))
    {
        if (line.empty())
            continue;
        size_t dash = line.find('-');
        if (dash == string::npos)
            continue;

        int u = getNode(stoll(line.substr(0, dash)));
        string rest = line.substr(dash + 1);
        stringstream ss(rest);
        string tok;
        while (getline(ss, tok, ','))
        {
            if (tok.empty())
                continue;
            int v = getNode(stoll(tok));
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
    }

    int N = (int)idOf.size();

    auto bfs = [&](int s)
    {
        vector<int> d(N, -1);
        queue<int> q;
        d[s] = 0;
        q.push(s);
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            for (int v : adj[u])
                if (d[v] < 0)
                {
                    d[v] = d[u] + 1;
                    q.push(v);
                }
        }
        return d;
    };

    // corners of a full grid are exactly the degree-2 nodes
    vector<int> corners;
    for (int i = 0; i < N; i++)
        if (adj[i].size() == 2)
            corners.push_back(i);

    int center = -1;

    if (corners.size() == 4)
    {
        int a = corners[0];
        vector<int> da = bfs(a);

        // opposite corner = farthest corner from a
        int b = -1;
        for (int c : corners)
            if (c != a && (b < 0 || da[c] > da[b]))
                b = c;

        int side = da[b] / 2 + 1; // grid is side x side
        int k = side - 1;         // distance from a corner to the centre

        // a perpendicular corner: distance k from a, but not the opposite one
        int c2 = -1;
        for (int c : corners)
            if (c != a && c != b && da[c] == k)
            {
                c2 = c;
                break;
            }

        if (c2 >= 0)
        {
            vector<int> dc = bfs(c2);
            int found = -1, cnt = 0;
            for (int v = 0; v < N; v++)
                if (da[v] == k && dc[v] == k)
                {
                    found = v;
                    cnt++;
                }
            if (cnt == 1)
                center = found;
        }
    }

    // fallback: true graph centre = node with smallest eccentricity
    if (center < 0)
    {
        int bestEcc = N + 1;
        for (int s = 0; s < N && N <= 20000; s++)
        {
            vector<int> d = bfs(s);
            int ecc = 0;
            for (int v = 0; v < N; v++)
                ecc = max(ecc, d[v]);
            if (ecc < bestEcc)
            {
                bestEcc = ecc;
                center = s;
            }
        }
    }

    if (center < 0)
    {
        cout << "could not determine centre\n";
        return 0;
    }

    cout << "lights: " << N << "\n";
    cout << "centre light ID: " << idOf[center] << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
