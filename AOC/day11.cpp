#include <iostream>
#include <string>
#include <sstream>
#include <cstdio>
#include <ctime>

using namespace std;

struct Instr
{
    int kind;      // 0: acc = acc + X   1: acc = X - acc
    long long x;
    int cond;      // 0: none, 1: acc < y, 2: acc > y
    long long y;
};

static string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    const long long ITEM = 2026;
    long long acc = ITEM;

    string line;
    int executed = 0;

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
            in.kind = 0; // acc = acc + X
        }
        else
        {
            in.x = stoll(b);
            in.kind = 1; // acc = X - acc
        }

        bool run = true;
        if (in.cond == 1)
            run = (acc < in.y);
        else if (in.cond == 2)
            run = (acc > in.y);

        if (run)
        {
            if (in.kind == 0)
                acc = acc + in.x;
            else
                acc = in.x - acc;
            executed++;
        }
    }

    cout << "item: " << ITEM << "\n";
    cout << "instructions executed: " << executed << "\n";
    cout << "location ID: " << acc << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
