#include <iostream>
#include <vector>
#include <string>
#include <utility>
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

    vector<string> g;
    string line;
    while (cin >> line)
        if (line.find_first_not_of(".#") == string::npos)
            g.push_back(line);

    if (g.empty())
    {
        cout << "empty grid\n";
        return 0;
    }

    int R = (int)g.size();
    int C = (int)g[0].size();

    vector<pair<int, int>> pts;
    for (int r = 0; r < R; r++)
        for (int c = 0; c < C; c++)
            if (g[r][c] == '#')
                pts.push_back({r, c});

    long long twice = 0; // every square is found twice, once per diagonal

    int T = (int)pts.size();
    for (int i = 0; i < T; i++)
    {
        int x1 = pts[i].first, y1 = pts[i].second;
        for (int j = i + 1; j < T; j++)
        {
            int x2 = pts[j].first, y2 = pts[j].second;
            int dx = x2 - x1, dy = y2 - y1;

            // treat the pair as a diagonal; the other corners are integers
            // only when dx and dy have the same parity
            if (((dx + dy) & 1))
                continue;

            int sx = x1 + x2, sy = y1 + y2; // twice the midpoint

            int bx = (sx - dy) / 2, by = (sy + dx) / 2;
            int ex = (sx + dy) / 2, ey = (sy - dx) / 2;

            if (bx >= 0 && bx < R && by >= 0 && by < C &&
                ex >= 0 && ex < R && ey >= 0 && ey < C &&
                g[bx][by] == '#' && g[ex][ey] == '#')
            {
                twice++;
            }
        }
    }

    cout << "grid: " << R << " x " << C << "\n";
    cout << "trees: " << T << "\n";
    cout << "squares: " << twice / 2 << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
