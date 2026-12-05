#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <algorithm>
#include <cstdio>
#include <ctime>

using namespace std;

// button kinds
enum Kind { APPEND, MUL, DIV, REPLACE, OCT, BKSP };

struct Button
{
    Kind kind;
    string a, b;              // operands as text (multi-digit safe)
    unsigned long long num;   // numeric operand for *A and /A
};

// Part 2 rule: the screen holds at most 4 digits (0..9999).
// If a press would exceed that, the press does nothing.
static bool apply4(const Button &bt, unsigned long long v, unsigned long long &out)
{
    switch (bt.kind)
    {
    case APPEND:
    {
        string s = to_string(v);
        if (s == "0")
            s = bt.a;
        else
            s += bt.a;
        if (s.size() > 4)
            return false;
        out = stoull(s);
        return true;
    }
    case MUL:
        if (bt.num == 0)
        {
            out = 0;
            return true;
        }
        if (v > 9999 / bt.num) // product would be > 9999
            return false;
        out = v * bt.num;
        return true;

    case DIV:
        if (bt.num == 0)
            return false;
        out = v / bt.num;
        return true;

    case REPLACE:
    {
        string s = to_string(v), r;
        for (size_t i = 0; i < s.size();)
        {
            if (!bt.a.empty() && s.compare(i, bt.a.size(), bt.a) == 0)
            {
                r += bt.b;
                i += bt.a.size();
            }
            else
            {
                r += s[i++];
            }
        }
        size_t k = r.find_first_not_of('0');
        if (k == string::npos)
        {
            out = 0;
            return true;
        }
        string t = r.substr(k);
        if (t.size() > 4)
            return false;
        out = stoull(t);
        return true;
    }
    case OCT:
    {
        if (v == 0)
        {
            out = 0;
            return true;
        }
        string s;
        unsigned long long x = v;
        while (x)
        {
            s += char('0' + x % 8);
            x /= 8;
        }
        if (s.size() > 4) // octal is longer than decimal for v >= 8
            return false;
        reverse(s.begin(), s.end());
        out = stoull(s);
        return true;
    }
    case BKSP:
    {
        string s = to_string(v);
        if (s.size() <= 1)
            out = 0;
        else
        {
            s.pop_back();
            out = stoull(s);
        }
        return true;
    }
    }
    return false;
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

    // only 10000 possible screen values, so just flood the whole reachable set
    vector<char> visited(10000, 0);
    queue<unsigned long long> q;
    visited[0] = 1;
    q.push(0);

    while (!q.empty())
    {
        unsigned long long v = q.front();
        q.pop();

        for (const Button &bt : buttons)
        {
            unsigned long long w;
            if (!apply4(bt, v, w))
                continue; // would exceed 4 digits => press does nothing
            if (w > 9999 || visited[w])
                continue;
            visited[w] = 1;
            q.push(w);
        }
    }

    long long count = 0, sum = 0;
    for (int v = 0; v <= 9999; v++)
        if (visited[v])
        {
            count++;
            sum += v;
        }

    cout << "buttons: " << buttons.size() << "\n";
    cout << "reachable numbers: " << count << "\n";
    cout << "sum: " << sum << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
