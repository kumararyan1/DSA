#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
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

    // slurp the whole input
    stringstream buf;
    buf << cin.rdbuf();
    string s = buf.str();

    // pull out every integer (works even if the file is "L68" / "abc12" style)
    map<long long, int> freq;
    for (size_t i = 0; i < s.size();)
    {
        bool neg = false;
        if (s[i] == '-' && i + 1 < s.size() && isdigit((unsigned char)s[i + 1]))
        {
            neg = true;
            i++;
        }
        if (isdigit((unsigned char)s[i]))
        {
            long long val = 0;
            while (i < s.size() && isdigit((unsigned char)s[i]))
                val = val * 10 + (s[i++] - '0');
            freq[neg ? -val : val]++;
        }
        else
        {
            i++;
        }
    }

    // sort by count asc, then value asc; take least 3
    vector<pair<int, long long>> v;
    for (auto &p : freq)
        v.push_back({p.second, p.first});

    sort(v.begin(), v.end(), [](const auto &a, const auto &b) {
        if (a.first != b.first)
            return a.first < b.first;
        return a.second < b.second;
    });
    int temp=1;
    cout << "distinct numbers: " << v.size() << "\n";
    int k = min(3, (int)v.size());
    for (int i = 0; i < k; i++){
        cout << "least " << i + 1 << ": " << v[i].second
             << "  (x" << v[i].first << ")\n";
        temp = temp*v[i].second;
    }
    cout<<temp<<"\n";


#ifdef ONLINEJUDGE
    fprintf(stderr, "\n>> Runtime: %.10fs\n", (double)(clock() - tStart) / CLOCKS_PER_SEC);
#endif
    return 0;
}
