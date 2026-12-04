#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <ctime>

using namespace std;

// smallest block length p such that repeating s[0..p-1] explains every known color
static int minInstructions(const string &s)
{
    int n = (int)s.size();

    vector<int> pos;   // positions that are not '?'
    string ch;
    for (int i = 0; i < n; i++)
    {
        if (s[i] != '?')
        {
            pos.push_back(i);
            ch.push_back(s[i]);
        }
    }
    if (pos.empty())
        return 1; // fully illegible: any single instruction works

    int m = (int)pos.size();
    vector<int> firstChar(n + 1, -1), stamp(n + 1, -1);

    for (int p = 1; p <= n; p++)
    {
        bool ok = true;
        for (int k = 0; k < m; k++)
        {
            int r = pos[k] % p; // which instruction slot this position lands on
            if (stamp[r] != p)
            {
                stamp[r] = p;
                firstChar[r] = ch[k];
            }
            else if (firstChar[r] != ch[k])
            {
                ok = false;
                break;
            }
        }
        if (ok)
            return p;
    }
    return n;
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    string line;
    long long total = 0;
    int lines = 0;

    while (cin >> line)
    {
        if (line.find_first_not_of("roygbv?") != string::npos)
            continue; // skip junk lines

        int p = minInstructions(line);
        total += p;
        lines++;

#ifdef PRINT_EACH
        cout << line << " -> " << p << "\n";
#endif
    }

    cout << "barcodes: " << lines << "\n";
    cout << "total instructions: " << total << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
