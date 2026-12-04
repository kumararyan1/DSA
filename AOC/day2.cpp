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

    // load the whole program, ignoring whitespace
    string tok, prog;
    while (cin >> tok)
        prog += tok;

    const string colors = "roygbv"; // index = position in the repeating pattern
    long long total = 0;
    int cur = 0; // robot starts on a red waypoint
    int moves = 0;

    for (char ch : prog)
    {
        size_t idx = colors.find((char)tolower((unsigned char)ch));
        if (idx == string::npos)
            continue; // skip anything that isn't r/o/y/g/b/v

        int d = ((int)idx - cur + 6) % 6; // steps to the NEXT waypoint of that color
        if (d == 0)
            d = 6; // same color => full lap
        total += d;
        cur = (int)idx;
        moves++;
    }

    cout << "instructions: " << moves << "\n";
    cout << "total distance: " << total << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
