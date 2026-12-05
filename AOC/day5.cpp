#include <iostream>
#include <vector>
#include <string>
#include <unordered_set>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

// button kinds
enum Kind { APPEND, MUL, DIV, REPLACE, OCT, BKSP };

struct Button
{
    Kind kind;
    string a, b;              // operands as text (works for multi-digit too)
    unsigned long long num;   // numeric operand for *A and /A
};

static unsigned long long apply(const Button &bt, unsigned long long v)
{
    switch (bt.kind)
    {
    case APPEND:
    {
        string s = to_string(v);
        if (s == "0")
            s = bt.a; // 0 is replaced, not appended to
        else
            s += bt.a;
        return stoull(s);
    }
    case MUL:
        return v * bt.num;
    case DIV:
        return bt.num == 0 ? v : v / bt.num; // floor (values are non-negative)
    case REPLACE:
    {
        string s = to_string(v), out;
        for (size_t i = 0; i < s.size();)
        {
            if (!bt.a.empty() && s.compare(i, bt.a.size(), bt.a) == 0)
            {
                out += bt.b;
                i += bt.a.size();
            }
            else
            {
                out += s[i++];
            }
        }
        size_t k = out.find_first_not_of('0');
        if (k == string::npos)
            return 0;
        return stoull(out.substr(k));
    }
    case OCT:
    {
        if (v == 0)
            return 0;
        string s;
        unsigned long long x = v;
        while (x)
        {
            s += char('0' + x % 8);
            x /= 8;
        }
        reverse(s.begin(), s.end());
        return stoull(s);
    }
    case BKSP:
    {
        string s = to_string(v);
        if (s.size() <= 1)
            return 0;
        s.pop_back();
        return stoull(s);
    }
    }
    return v;
}

static Button parseButton(const string &t)
{
    Button bt{OCT, "", "", 0};
    if (t == "oct")
    {
        bt.kind = OCT;
    }
    else if (t == "bksp")
    {
        bt.kind = BKSP;
    }
    else if (!t.empty() && t[0] == '*')
    {
        bt.kind = MUL;
        bt.a = t.substr(1);
        bt.num = stoull(bt.a);
    }
    else if (!t.empty() && t[0] == '/')
    {
        bt.kind = DIV;
        bt.a = t.substr(1);
        bt.num = stoull(bt.a);
    }
    else
    {
        size_t ar = t.find("->");
        if (ar != string::npos)
        {
            bt.kind = REPLACE;
            bt.a = t.substr(0, ar);
            bt.b = t.substr(ar + 2);
        }
        else
        {
            bt.kind = APPEND;
            bt.a = t;
        }
    }
    return bt;
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    // read the whole file, pull out every [..] token
    string all((istreambuf_iterator<char>(cin)), istreambuf_iterator<char>());

    vector<Button> buttons;
    for (size_t i = 0; i < all.size(); i++)
    {
        if (all[i] == '[')
        {
            size_t j = all.find(']', i + 1);
            if (j == string::npos)
                break;
            string tok = all.substr(i + 1, j - i - 1);
            if (!tok.empty())
                buttons.push_back(parseButton(tok));
            i = j;
        }
    }

    if (buttons.empty())
    {
        cout << "no buttons found - put the puzzle input in input.txt\n";
        return 0;
    }

    // BFS: at most 3 presses from 0
    unordered_set<unsigned long long> reached;
    reached.insert(0);
    vector<unsigned long long> frontier{0};

    for (int depth = 0; depth < 3; depth++)
    {
        vector<unsigned long long> next;
        for (unsigned long long v : frontier)
            for (const Button &bt : buttons)
            {
                unsigned long long w = apply(bt, v);
                if (reached.insert(w).second)
                    next.push_back(w);
            }
        frontier.swap(next);
    }

    unsigned long long sum = 0;
    for (unsigned long long v : reached)
        sum += v;

    cout << "buttons: " << buttons.size() << "\n";
    cout << "reachable numbers: " << reached.size() << "\n";
    cout << "sum: " << sum << "\n";

#ifdef PRINT_ALL
    vector<unsigned long long> vals(reached.begin(), reached.end());
    sort(vals.begin(), vals.end());
    cout << "values:";
    for (auto v : vals)
        cout << ' ' << v;
    cout << "\n";
#endif

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
