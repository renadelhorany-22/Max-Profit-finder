#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>
using namespace std;

struct Trade {
    int buy = -1;
    int sell = -1;
    long long profit = 0;
};

struct Sub {
    long long sum;
    int l, r;
};

Sub maxSubarray(const vector<long long>& d, int lo, int hi) {
    if (lo == hi) return {d[lo], lo, lo};
    int mid = (lo + hi) / 2;
    Sub left = maxSubarray(d, lo, mid);
    Sub right = maxSubarray(d, mid + 1, hi);


    long long sum = 0, bestL = d[mid];
    int l = mid;
    for (int i = mid; i >= lo; i--) {
        sum += d[i];
        if (sum > bestL) { bestL = sum; l = i; }
    }
    sum = 0;
    long long bestR = d[mid + 1];
    int r = mid + 1;
    for (int i = mid + 1; i <= hi; i++) {
        sum += d[i];
        if (sum > bestR) { bestR = sum; r = i; }
    }
    Sub cross = {bestL + bestR, l, r};

    Sub best = left;
    if (right.sum > best.sum) best = right;
    if (cross.sum > best.sum) best = cross;
    return best;
}

Trade maxProfitDC(const vector<int>& p) {
    Trade t;
    if (p.size() < 2) return t;
    vector<long long> d(p.size() - 1);
    for (size_t i = 0; i + 1 < p.size(); i++) d[i] = (long long)p[i + 1] - p[i];
    Sub s = maxSubarray(d, 0, (int)d.size() - 1);
    if (s.sum > 0) { t.buy = s.l; t.sell = s.r + 1; t.profit = s.sum; }
    return t;
}


Trade maxProfitLinear(const vector<int>& p) {
    Trade t;
    if (p.size() < 2) return t;
    int minIdx = 0;
    for (size_t i = 1; i < p.size(); i++) {
        if (p[i] < p[minIdx]) minIdx = (int)i;
        long long profit = (long long)p[i] - p[minIdx];
        if (profit > t.profit) { t.profit = profit; t.buy = minIdx; t.sell = (int)i; }
    }
    return t;
}


long long bruteForce(const vector<int>& p) {
    long long best = 0;
    for (size_t i = 0; i < p.size(); i++)
        for (size_t j = i + 1; j < p.size(); j++) best = max(best, (long long)p[j] - p[i]);
    return best;
}


static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { cout << "FAIL line " << __LINE__ << ": " #cond "\n"; failures++; } } while (0)

void runTests() {
    cout << "=== Unit tests ===\n";
    vector<int> a = {7, 1, 5, 3, 6, 4};
    Trade x = maxProfitDC(a), y = maxProfitLinear(a);
    CHECK(x.profit == 5 && x.buy == 1 && x.sell == 4);
    CHECK(y.profit == 5 && y.buy == 1 && y.sell == 4);

    vector<int> b = {7, 6, 4, 3, 1};
    CHECK(maxProfitDC(b).profit == 0 && maxProfitLinear(b).profit == 0);
    CHECK(maxProfitDC(b).buy == -1 && maxProfitLinear(b).sell == -1);

    CHECK(maxProfitDC({}).profit == 0 && maxProfitLinear({}).profit == 0);
    CHECK(maxProfitDC({5}).profit == 0 && maxProfitLinear({5}).profit == 0);
    CHECK(maxProfitDC({1, 9}).profit == 8 && maxProfitLinear({1, 9}).profit == 8);
    CHECK(maxProfitDC({9, 1}).profit == 0 && maxProfitLinear({9, 1}).profit == 0);
    CHECK(maxProfitDC({3, 3, 3}).profit == 0 && maxProfitLinear({3, 3, 3}).profit == 0);

    vector<int> c = {5, 2, 8, 9};
    Trade z = maxProfitDC(c);
    CHECK(z.buy == 1 && z.sell == 3 && z.profit == 7);

    mt19937 rng(1);
    for (int it = 0; it < 2000; it++) {
        int n = 1 + rng() % 60;
        vector<int> p(n);
        for (int& v : p) v = 1 + rng() % 100;
        long long want = bruteForce(p);
        Trade d = maxProfitDC(p), l = maxProfitLinear(p);
        CHECK(d.profit == want); CHECK(l.profit == want);
        if (want > 0) {
            CHECK(d.buy < d.sell && (long long)p[d.sell] - p[d.buy] == want);
            CHECK(l.buy < l.sell && (long long)p[l.sell] - p[l.buy] == want);
        }
    }
    if (failures == 0) cout << "All tests passed\n\n";
    else cout << failures << " test(s) FAILED\n\n";
}

vector<int> randomWalk(int n, mt19937& rng) {
    vector<int> p(n);
    int price = 1000000;
    for (int& v : p) {
        price += (int)(rng() % 2001) - 1000;
        if (price < 1) price = 1;
        v = price;
    }
    return p;
}

vector<int> readCsv(const string& path) {
    ifstream in(path.c_str());
    vector<int> p;
    string line;
    getline(in, line);
    while (getline(in, line)) {
        size_t comma = line.find(',');
        if (comma != string::npos) p.push_back(atoi(line.substr(comma + 1).c_str()));
    }
    return p;
}

template <typename F>
double timeMs(F f, int reps) {
    double best = 1e18;
    for (int r = 0; r < reps; r++) {
        auto t0 = chrono::high_resolution_clock::now();
        f();
        auto t1 = chrono::high_resolution_clock::now();
        best = min(best, chrono::duration<double, milli>(t1 - t0).count());
    }
    return best;
}

int main() {
    runTests();
    mt19937 rng(42);

    {
        vector<int> p = randomWalk(1000, rng);
        ofstream out("prices.csv");
        out << "day,price\n";
        for (int i = 0; i < (int)p.size(); i++) out << i << "," << p[i] << "\n";
        out.close();

        vector<int> q = readCsv("prices.csv");
        Trade a = maxProfitDC(q), b = maxProfitLinear(q);
        cout << "=== prices.csv (" << q.size() << " days) ===\n";
        cout << "Divide and conquer: buy day " << a.buy << " (" << q[a.buy] << "), sell day "
             << a.sell << " (" << q[a.sell] << "), profit " << a.profit << "\n";
        cout << "Linear scan:        buy day " << b.buy << " (" << q[b.buy] << "), sell day "
             << b.sell << " (" << q[b.sell] << "), profit " << b.profit << "\n\n";
    }


    cout << "=== Running time (ms) ===\n";
    cout << "n,divide_conquer_ms,linear_scan_ms\n";
    for (int n : {1000, 10000, 100000, 1000000, 10000000}) {
        vector<int> p = randomWalk(n, rng);
        Trade a, b;
        double dc = timeMs([&] { a = maxProfitDC(p); }, 3);
        double ls = timeMs([&] { b = maxProfitLinear(p); }, 3);
        if (a.profit != b.profit) { cout << "MISMATCH\n"; return 1; }
        cout << n << "," << dc << "," << ls << "\n";
    }
    return 0;
}
