#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <unordered_map>
#include <cmath>
#include <cstdio>
#include <ctime>

using namespace std;

struct From
{
    string a, b;
    double dx, dy;
};

struct Between
{
    string z, x, y;
};

static bool parsePair(const string &s, double &a, double &b)
{
    size_t comma = s.find(',');
    if (comma == string::npos)
        return false;
    try
    {
        a = stod(s.substr(0, comma));
        b = stod(s.substr(comma + 1));
    }
    catch (...)
    {
        return false;
    }
    return true;
}

int main()
{
#ifdef ONLINEJUDGE
    clock_t tStart = clock();
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);
#endif

    vector<pair<string, pair<double, double>>> ats;
    vector<From> froms;
    vector<Between> betweens;

    string line;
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

        if (kind == "at")
        {
            string coord;
            double x, y;
            if (ss >> coord && parsePair(coord, x, y))
                ats.push_back({name, {x, y}});
        }
        else if (kind == "between")
        {
            string x, andw, y;
            if (ss >> x >> andw >> y)
                betweens.push_back({name, x, y});
        }
        else
        {
            // "<name> is +dx,+dy from <other>"
            double dx, dy;
            string fromw, other;
            if (parsePair(kind, dx, dy) && ss >> fromw >> other)
                froms.push_back({name, other, dx, dy});
        }
    }

    unordered_map<string, pair<double, double>> K;

    bool changed = true;
    while (changed)
    {
        changed = false;

        for (auto &p : ats)
            if (!K.count(p.first))
            {
                K[p.first] = p.second;
                changed = true;
            }

        for (auto &f : froms)
        {
            bool ha = K.count(f.a), hb = K.count(f.b);
            if (ha && !hb)
            {
                K[f.b] = {K[f.a].first - f.dx, K[f.a].second - f.dy};
                changed = true;
            }
            else if (!ha && hb)
            {
                K[f.a] = {K[f.b].first + f.dx, K[f.b].second + f.dy};
                changed = true;
            }
        }

        for (auto &bt : betweens)
        {
            bool hz = K.count(bt.z), hx = K.count(bt.x), hy = K.count(bt.y);
            if (hx && hy && !hz)
            {
                K[bt.z] = {(K[bt.x].first + K[bt.y].first) / 2.0,
                           (K[bt.x].second + K[bt.y].second) / 2.0};
                changed = true;
            }
            else if (hz && hx && !hy)
            {
                K[bt.y] = {2 * K[bt.z].first - K[bt.x].first,
                           2 * K[bt.z].second - K[bt.x].second};
                changed = true;
            }
            else if (hz && hy && !hx)
            {
                K[bt.x] = {2 * K[bt.z].first - K[bt.y].first,
                           2 * K[bt.z].second - K[bt.y].second};
                changed = true;
            }
        }
    }

    cout << "locations resolved: " << K.size() << "\n";

    auto it = K.find("SHOVEL");
    if (it == K.end())
    {
        cout << "SHOVEL could not be resolved\n";
        return 0;
    }

    long long x = llround(it->second.first);
    long long y = llround(it->second.second);
    cout << "SHOVEL: " << x << "," << y << "\n";

#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
