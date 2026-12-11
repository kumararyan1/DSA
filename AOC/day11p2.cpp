#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

struct Instr
{
    int kind;   // 0: acc = acc + X    1: acc = X - acc
    long long x;
    int cond;   // 0 none, 1 acc < y, 2 acc > y
    long long y;
};

struct Iv
{
    long long lo, hi; // inclusive integer interval
};

static string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static void normalize(vector<Iv> &v)
{
    if (v.empty())
        return;
    sort(v.begin(), v.end(), [](const Iv &a, const Iv &b) {
        return a.lo < b.lo;
    });
    vector<Iv> out;
    for (const Iv &cur : v)
    {
        if (out.empty() || cur.lo > out.back().hi + 1)
            out.push_back(cur);
        else
            out.back().hi = max(out.back().hi, cur.hi);
    }
    v.swap(out);
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    vector<Instr> prog;

    string line;
    while (getline(cin, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        line = trim(line);
        if (line.empty())
            continue;

        Instr in{};
        in.cond = 0;

        string core = line;
        size_t ifpos = line.find(" if ");
        if (ifpos != string::npos)
        {
            string cond = trim(line.substr(ifpos + 4));
            core = trim(line.substr(0, ifpos));
            stringstream cs(cond);
            string accTok, op;
            if (!(cs >> accTok >> op >> in.y))
                continue;
            in.cond = (op == "<") ? 1 : 2;
        }

        stringstream ss(core);
        string a, eq, b;
        if (!(ss >> a >> eq >> b))
            continue;

        if (b == "acc")
        {
            string plus;
            ss >> plus >> in.x;
            in.kind = 0;
        }
        else
        {
            in.x = stoll(b);
            in.kind = 1;
        }
        prog.push_back(in);
    }

    // T = set of accumulator values (before the current instruction) that can
    // still lead to 2026.  It is always exactly a union of integer intervals.
    vector<Iv> T;
    T.push_back({2026, 2026});

    for (int idx = (int)prog.size() - 1; idx >= 0; idx--)
    {
        const Instr &in = prog[idx];
        vector<Iv> nxt;
        nxt.reserve(T.size() * 2);

        for (const Iv &iv : T)
        {
            long long lo = iv.lo, hi = iv.hi;

            // ---- A: the instruction RUNS.  Need cond(acc_before) and op(t) in T.
            // t is the accumulator before this instruction; op(t) must land in [lo,hi].
            long long t1, t2;
            if (in.kind == 0) // op(t) = t + x  =>  t = u - x
            {
                t1 = lo - in.x;
                t2 = hi - in.x;
            }
            else // op(t) = x - t  =>  t = x - u
            {
                t1 = in.x - hi;
                t2 = in.x - lo;
            }

            if (in.cond == 0)
            {
                nxt.push_back({t1, t2});
            }
            else if (in.cond == 1) // runs when t < y
            {
                long long ahi = min(t2, in.y - 1);
                if (t1 <= ahi)
                    nxt.push_back({t1, ahi});
            }
            else // runs when t > y
            {
                long long alo = max(t1, in.y + 1);
                if (alo <= t2)
                    nxt.push_back({alo, t2});
            }

            // ---- B: the instruction is SKIPPED.  Then op(t) = t, so t in T,
            // and the condition must be false.
            if (in.cond == 1) // skipped when t >= y
            {
                long long blo = max(lo, in.y);
                if (blo <= hi)
                    nxt.push_back({blo, hi});
            }
            else if (in.cond == 2) // skipped when t <= y
            {
                long long bhi = min(hi, in.y);
                if (lo <= bhi)
                    nxt.push_back({lo, bhi});
            }
        }

        normalize(nxt);
        T.swap(nxt);
    }

    __int128 total = 0;
    for (const Iv &iv : T)
        total += (__int128)(iv.hi - iv.lo + 1);

    auto print128 = [](__int128 v)
    {
        if (v == 0)
        {
            cout << 0;
            return;
        }
        string s;
        while (v)
        {
            s += char('0' + (int)(v % 10));
            v /= 10;
        }
        reverse(s.begin(), s.end());
        cout << s;
    };

    cout << "instructions: " << prog.size() << "\n";
    cout << "intervals: " << T.size() << "\n";
    cout << "location IDs producing 2026: ";
    print128(total);
    cout << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
