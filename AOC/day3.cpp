#include <iostream>
#include <vector>
#include <string>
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

    // read the grid, one row per token (skips blank lines)
    vector<string> g;
    string line;
    while (cin >> line)
    {
        if (line.find_first_not_of(".#") == string::npos)
            g.push_back(line);
    }

    if (g.empty())
    {
        cout << "empty grid\n";
        return 0;
    }

    int R = (int)g.size();
    int C = (int)g[0].size();
    long long squares = 0;
    vector<int> cols;

    // every square is counted once, using its TOP edge as the anchor
    for (int r = 0; r < R; r++)
    {
        cols.clear();
        for (int c = 0; c < C; c++)
            if (g[r][c] == '#')
                cols.push_back(c);

        int k = (int)cols.size();
        for (int a = 0; a < k; a++)
        {
            for (int b = a + 1; b < k; b++)
            {
                int side = cols[b] - cols[a];
                int bottom = r + side;
                if (bottom < R && g[bottom][cols[a]] == '#' && g[bottom][cols[b]] == '#')
                    squares++;
            }
        }
    }

    cout << "grid: " << R << " x " << C << "\n";
    cout << "squares: " << squares << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
