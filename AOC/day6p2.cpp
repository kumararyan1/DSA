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

#ifdef SMALL_EXAMPLE
static const long long T1X = 11, T1Y = 20;
static const long long T2X = 10, T2Y = 22;
static const long long T3X = 12, T3Y = 20;
static const long long WANT_ID = 7;
#else
static const long long T1X = 47, T1Y = 30;
static const long long T2X = 29, T2Y = 59;
static const long long T3X = 56, T3Y = 35;
static const long long WANT_ID = 2026;
#endif

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    unordered_map<long long, int> idx; // light ID -> internal index
    vector<long long> idOf;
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
        stringstream ss(line.substr(dash + 1));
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

    // corners = degree-2 nodes
    vector<int> corners;
    for (int i = 0; i < N; i++)
        if (adj[i].size() == 2)
            corners.push_back(i);

    if (corners.size() != 4)
    {
        cout << "unexpected graph: " << corners.size() << " corners\n";
        return 0;
    }

    int a = corners[0];
    vector<int> da = bfs(a);
    int b = -1;
    for (int c : corners)
        if (c != a && (b < 0 || da[c] > da[b]))
            b = c;

    int side = da[b] / 2 + 1;
    int k = side - 1; // centre is k from every corner

    int c2 = -1;
    for (int c : corners)
        if (c != a && c != b && da[c] == k)
        {
            c2 = c;
            break;
        }
    if (c2 < 0)
    {
        cout << "could not find a perpendicular corner\n";
        return 0;
    }

    vector<int> dc = bfs(c2);

    // embed the graph in integer grid coordinates
    vector<long long> px(N), py(N);
    for (int v = 0; v < N; v++)
    {
        long long x = (da[v] + k - dc[v]) / 2;
        px[v] = x;
        py[v] = da[v] - x;
    }

    int i1 = getNode(1), i2 = getNode(2), i3 = getNode(3);
    int want = getNode(WANT_ID);

    // the 8 symmetries of the square lattice
    static const int M[8][4] = {
        {1, 0, 0, 1}, {1, 0, 0, -1}, {-1, 0, 0, 1}, {-1, 0, 0, -1},
        {0, 1, 1, 0}, {0, -1, 1, 0}, {0, 1, -1, 0}, {0, -1, -1, 0}};

    long long ansX = 0, ansY = 0;
    int matches = 0;

    for (int m = 0; m < 8; m++)
    {
        int A = M[m][0], B = M[m][1], C = M[m][2], D = M[m][3];

        auto tx = [&](long long x, long long y) { return A * x + B * y; };
        auto ty = [&](long long x, long long y) { return C * x + D * y; };

        long long ox = T1X - tx(px[i1], py[i1]);
        long long oy = T1Y - ty(px[i1], py[i1]);

        if (tx(px[i2], py[i2]) + ox != T2X || ty(px[i2], py[i2]) + oy != T2Y)
            continue;
        if (tx(px[i3], py[i3]) + ox != T3X || ty(px[i3], py[i3]) + oy != T3Y)
            continue;

        matches++;
        ansX = tx(px[want], py[want]) + ox;
        ansY = ty(px[want], py[want]) + oy;
    }

    cout << "lights: " << N << "\n";
    cout << "grid side: " << side << "\n";

    // part 1: the centre light
    long long half = k / 2;
    for (int v = 0; v < N; v++)
        if (px[v] == half && py[v] == half)
            cout << "centre light ID: " << idOf[v] << "\n";

    // part 2
    cout << "orientation matches: " << matches << "\n";
    cout << "light " << WANT_ID << " at: " << ansX << "," << ansY << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
