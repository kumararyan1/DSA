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

    // part 2: the whole document is ONE barcode, so drop every newline
    string tok, s;
    while (cin >> tok)
        s += tok;

    int n = (int)s.size();

    vector<int> pos; // known (non-'?') positions
    string ch;
    for (int i = 0; i < n; i++)
    {
        if (s[i] != '?')
        {
            pos.push_back(i);
            ch.push_back(s[i]);
        }
    }
    int m = (int)pos.size();

    vector<int> firstChar(n + 1, -1), stamp(n + 1, -1);
    int ans = n;

    for (int p = 1; p <= n; p++)
    {
        bool ok = true;
        for (int k = 0; k < m; k++)
        {
            int r = pos[k] % p;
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
        {
            ans = p;
            break;
        }
    }

    cout << "barcode length: " << n << "\n";
    cout << "known colors: " << m << "\n";
    cout << "min instructions: " << ans << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
