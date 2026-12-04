#include <iostream>
#include <string>
#include <cctype>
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

    string tok, prog;
    while (cin >> tok)
        prog += tok;

    const string colors = "roygbv"; // r=0 o=1 y=2 g=3 b=4 v=5

    long long cnt[6] = {0};
    long long n = 0;
    for (char ch : prog)
    {
        size_t idx = colors.find((char)tolower((unsigned char)ch));
        if (idx != string::npos)
        {
            cnt[idx]++;
            n++;
        }
    }

    int cur = 0; // start on red
    long long total = 0;
    string order;
    order.reserve(n);

    cout << "counts: r=" << cnt[0] << " o=" << cnt[1] << " y=" << cnt[2]
         << " g=" << cnt[3] << " b=" << cnt[4] << " v=" << cnt[5] << "\n";
    cout << "instructions: " << n << "\n";

    // greedy: each move pick the still-available color with the largest distance
    for (long long step = 0; step < n; step++)
    {
        int best = -1, bestD = -1;
        for (int c = 0; c < 6; c++)
        {
            if (cnt[c] == 0)
                continue;
            int d = (c - cur + 6) % 6; // 0 means same color => full lap
            if (d == 0)
                d = 6;
            if (d > bestD)
            {
                bestD = d;
                best = c;
            }
        }
        total += bestD;
        cnt[best]--;
        cur = best;
        order += colors[best];
    }

    cout << "total distance: " << total << "\n";
    cout << "rearranged: " << order << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
