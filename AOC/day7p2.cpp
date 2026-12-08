#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

static const long long MOD = 1000000007LL;

static long long modpow(long long a, long long e)
{
    long long r = 1;
    a %= MOD;
    while (e)
    {
        if (e & 1)
            r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

struct Rel
{
    char type;              // 'a' = at, 'f' = from, 'b' = between
    int a, x, y;
    long long dx, dy;
};

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    unordered_map<string, int> ids;
    vector<string> nameOf;
    auto get = [&](const string &s) -> int
    {
        auto it = ids.find(s);
        if (it != ids.end())
            return it->second;
        int i = (int)nameOf.size();
        ids[s] = i;
        nameOf.push_back(s);
        return i;
    };

    string line;
    vector<Rel> rels;
    while (getline(cin, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        stringstream ss(line);
        string name, is, kind;
        if (!(ss >> name >> is >> kind))
            continue;

        Rel r{};
        r.a = get(name);

        if (kind == "at")
        {
            string coord;
            if (!(ss >> coord))
                continue;
            size_t comma = coord.find(',');
            r.type = 'a';
            r.dx = stoll(coord.substr(0, comma));
            r.dy = stoll(coord.substr(comma + 1));
        }
        else if (kind == "between")
        {
            string x, andw, y;
            if (!(ss >> x >> andw >> y))
                continue;
            r.type = 'b';
            r.x = get(x);
            r.y = get(y);
        }
        else
        {
            size_t comma = kind.find(',');
            string fromw, other;
            if (comma == string::npos || !(ss >> fromw >> other))
                continue;
            r.type = 'f';
            r.dx = stoll(kind.substr(0, comma));
            r.dy = stoll(kind.substr(comma + 1));
            r.x = get(other);
        }
        rels.push_back(r);
    }

    int n = (int)nameOf.size();
    int m = (int)rels.size();

    // Solve one coordinate axis at a time.
    // at:      X = c
    // from:    Y - X = d
    // between: 2Z - X - Y = 0
    vector<vector<long long>> A(m, vector<long long>(n, 0));
    vector<long long> bx(m), by(m);

    for (int r = 0; r < m; r++)
    {
        const Rel &q = rels[r];
        if (q.type == 'a')
        {
            A[r][q.a] = 1;
            bx[r] = q.dx;
            by[r] = q.dy;
        }
        else if (q.type == 'f')
        {
            A[r][q.a] = (A[r][q.a] + 1) % MOD;
            A[r][q.x] = (A[r][q.x] - 1 + MOD) % MOD;
            bx[r] = q.dx;
            by[r] = q.dy;
        }
        else
        {
            A[r][q.a] = (A[r][q.a] + 2) % MOD;
            A[r][q.x] = (A[r][q.x] - 1 + MOD) % MOD;
            A[r][q.y] = (A[r][q.y] - 1 + MOD) % MOD;
        }
    }

    // Gaussian elimination (RREF). Returns value of each uniquely determined
    // variable, or "not determined".
    auto solve = [&](vector<long long> b)
    {
        vector<vector<long long>> M = A; // copy
        vector<int> pivotRow(n, -1);
        vector<char> isPivotCol(n, 0);

        int row = 0;
        for (int col = 0; col < n && row < m; col++)
        {
            int pr = -1;
            for (int r = row; r < m; r++)
                if (M[r][col] != 0)
                {
                    pr = r;
                    break;
                }
            if (pr < 0)
                continue;

            swap(M[row], M[pr]);
            swap(b[row], b[pr]);

            long long inv = modpow(M[row][col], MOD - 2);
            for (int j = 0; j < n; j++)
                M[row][j] = M[row][j] * inv % MOD;
            b[row] = b[row] * inv % MOD;

            for (int r = 0; r < m; r++)
            {
                if (r == row || M[r][col] == 0)
                    continue;
                long long f = M[r][col];
                for (int j = 0; j < n; j++)
                    M[r][j] = (M[r][j] - f * M[row][j] % MOD + MOD) % MOD;
                b[r] = (b[r] - f * b[row] % MOD + MOD) % MOD;
            }

            pivotRow[col] = row;
            isPivotCol[col] = 1;
            row++;
        }

        vector<long long> val(n, 0);
        vector<char> known(n, 0);
        for (int col = 0; col < n; col++)
        {
            if (!isPivotCol[col])
                continue;
            int r = pivotRow[col];
            bool onlyThis = true;
            for (int j = 0; j < n; j++)
                if (j != col && !isPivotCol[j] && M[r][j] != 0)
                {
                    onlyThis = false;
                    break;
                }
            if (onlyThis)
            {
                long long v = b[r];
                if (v > MOD / 2)
                    v -= MOD; // keep the small (possibly negative) integer
                val[col] = v;
                known[col] = 1;
            }
        }
        return pair<vector<long long>, vector<char>>(val, known);
    };

    auto rx = solve(bx);
    auto ry = solve(by);

    auto show = [&](const string &who)
    {
        auto it = ids.find(who);
        if (it == ids.end())
        {
            cout << who << ": not in input\n";
            return;
        }
        int i = it->second;
        if (!rx.second[i] || !ry.second[i])
        {
            cout << who << ": coordinates are not uniquely determined\n";
            return;
        }
        cout << who << ": " << rx.first[i] << "," << ry.first[i] << "\n";
    };

    cout << "locations: " << n << "\n";
    show("SHOVEL");
    show("X");

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
