#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <ctime>

using namespace std;

// direction bits
static const int U = 1, R = 2, D = 4, L = 8;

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
        if (line.find_first_not_of(".#|-F7LJ") == string::npos && !line.empty())
            g.push_back(line);
    }

    if (g.empty())
    {
        cout << "no grid\n";
        return 0;
    }

    int rows = (int)g.size();
    int cols = (int)g[0].size();

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};
    const int bit[4] = {U, R, D, L};

    // iterate to a fixed point
    bool changed = true;
    while (changed)
    {
        changed = false;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (g[r][c] != '.')
                    continue;

                int definite = 0;   // neighbours that definitely connect back to us
                int possible = 0;   // directions that could still connect
                for (int d = 0; d < 4; d++)
                {
                    int nr = r + dr[d], nc = c + dc[d];
                    if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                        continue; // cannot connect off the board
                    char n = g[nr][nc];
                    if (n == '#')
                        continue;
                    if (n == '.')
                    {
                        possible |= bit[d];
                    }
                    else if (shapeMask(n) & bit[(d + 2) % 4])
                    {
                        definite |= bit[d];
                        possible |= bit[d];
                    }
                }

                // a trace always connects exactly two directions
                int deduced = 0;
                if (__builtin_popcount((unsigned)definite) == 2)
                    deduced = definite; // already has its two connections
                else if (__builtin_popcount((unsigned)possible) == 2)
                    deduced = possible; // only two choices exist at all

                if (deduced)
                {
                    g[r][c] = maskChar(deduced);
                    changed = true;
                }
            }
        }
    }

    long long total = 0;
    int unknown = 0;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
        {
            char ch = g[r][c];
            if (ch == '.')
                unknown++;
            else if (ch != '#')
                total += (long long)timeOf(ch) * (1 + r + 1000LL * c);
        }

    cout << "board: " << rows << " x " << cols << "\n";
    cout << "undeduced '.' left: " << unknown << "\n";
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
