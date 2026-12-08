#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <cstdio>
#include <ctime>

using namespace std;

static string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static long long firstInt(const string &s)
{
    for (size_t i = 0; i < s.size(); i++)
    {
        if (isdigit((unsigned char)s[i]) ||
            (s[i] == '-' && i + 1 < s.size() && isdigit((unsigned char)s[i + 1])))
        {
            size_t j = i + 1;
            while (j < s.size() && isdigit((unsigned char)s[j]))
                j++;
            return stoll(s.substr(i, j - i));
        }
    }
    return -1;
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    string seed;
    long long start = -1, length = -1;

    string line;
    while (getline(cin, line))
    {
        string low = line;
        for (char &ch : low)
            ch = (char)tolower((unsigned char)ch);

        if (low.find("seed") != string::npos)
        {
            size_t colon = line.find(':');
            string val = (colon == string::npos) ? line : line.substr(colon + 1);
            val = trim(val);
            string s;
            for (char ch : val)
                if (isalpha((unsigned char)ch))
                    s += ch;
            if (!s.empty())
                seed = s;
        }
        else if (low.find("start") != string::npos)
        {
            long long v = firstInt(line);
            if (v >= 0)
                start = v;
        }
        else if (low.find("length") != string::npos)
        {
            long long v = firstInt(line);
            if (v >= 0)
                length = v;
        }
    }

    if (seed.empty() || start < 0 || length < 0)
    {
        cout << "could not parse input (need seed, start, length)\n";
        return 0;
    }

    long long L0 = (long long)seed.size();

    // part 2: the security protocol adds 100000000000000 to "Password start"
    start += 100000000000000LL;

    // length after N steps: L(N) = L0 + N(N+1)/2
    auto lenAfter = [&](long long N) -> long long
    {
        __int128 v = (__int128)L0 + (__int128)N * (N + 1) / 2;
        return (long long)v;
    };

    // character at 0-indexed position p, tracing the copies backwards.
    // No string is ever built, so this works for astronomically large starts.
    auto charAt = [&](long long p) -> char
    {
        while (p >= L0)
        {
            // find smallest step N with L(N) > p
            long long hi = 1;
            while (lenAfter(hi) <= p)
                hi *= 2;

            long long lo = 1;
            while (lo < hi)
            {
                long long mid = lo + (hi - lo) / 2;
                if (lenAfter(mid) > p)
                    hi = mid;
                else
                    lo = mid + 1;
            }
            long long N = lo;

            long long offset = p - lenAfter(N - 1); // index inside this step's block
            // block = reverse of [N-1 .. 2N-2]
            p = 2 * (N - 1) - offset;
        }
        return seed[p];
    };

    long long first = start - 1;          // 0-indexed
    long long last = first + length - 1;  // inclusive

    string password;
    for (long long p = first; p <= last; p++)
        password += charAt(p);

    cout << "seed: " << seed << "\n";
    cout << "password start: " << start << "\n";
    cout << "password length: " << length << "\n";
    cout << "password: " << password << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
