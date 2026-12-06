// 2 次元の点集合 (i, A[i]) に可換群の重み W[i] が付いたもの．矩形領域の重みの和を取れる．
// 値域は勝手に座圧され，最適な段数になる
// https://github.com/tatyam-prime/kyopro_library/blob/master/WeightedWaveletMatrix.hpp
template<class K, class T = ll, int B = 16, auto Op = plus<>{}, auto Inv = negate<>{}>
class weighted_wavelet_matrix {
    static_assert(B == 2 || B == 4 || B == 16);
    static constexpr int bits = countr_zero(unsigned(B));
    static constexpr bool direct = integral<K> && sizeof(K) <= 8;
    struct Level {
        struct Rank { uint64_t mask = 0; int base = 0; };
        vector<array<Rank, B - 1>> blocks;
        array<vector<T>, B> pref;
        array<int, B> start{};
        int rank(int d, int i) const { // digits < d before i
            if (!d) return 0;
            auto [m, base] = blocks[i / 64][d - 1];
            return base + popcount(m & ((1ULL << (i % 64)) - 1));
        }
        int down(int d, int i, T* acc = nullptr) const {
            int k = rank(d, i);
            if (acc && d) *acc = Op(*acc, pref[d][k]);
            return start[d] + ((d + 1 == B ? i : rank(d + 1, i)) - k);
        }
    };
    vector<Level> levels;
    vector<K> keys;
    vector<T> total;
    int sigma = 0;
    int cut(const K& x) const {
        if constexpr (direct) if (keys.size() == 1)
            return x < keys[0] ? 0 : min<uint64_t>(sigma, uint64_t(x) - uint64_t(keys[0]));
        return ranges::lower_bound(keys, x, less<>{}) - keys.begin();
    }
    T query(int l, int r, int a, int b) const {
        T pos = total[0], neg = pos;
        if (a >= b || l == r) return pos;
        int u = l, v = r, s = ssize(levels) * bits;
        if (b == sigma) { pos = total[r]; neg = total[l]; v = u; }
        if (!a) r = l;
        for (const auto& h : levels) {
            if (l == r && u == v) break;
            s -= bits;
            int x = (a >> s) & (B - 1), y = (b >> s) & (B - 1);
            if (l != r && u != v && (a >> s) == (b >> s)) {
                u = l = h.down(x, l); v = r = h.down(x, r);
            } else {
                if (l != r) { l = h.down(x, l, &pos); r = h.down(x, r, &neg); }
                if (u != v) { u = h.down(y, u, &neg); v = h.down(y, v, &pos); }
            }
        }
        return Op(pos, Inv(neg));
    }
public:
    weighted_wavelet_matrix(const vector<K>& a, const vector<T>& w, T e = T{}) : total{e} {
        assert(a.size() == w.size() && a.size() <= INT_MAX);
        if (a.empty()) return;
        if constexpr (direct) {
            auto [lo, hi] = ranges::minmax(a);
            if (auto span = uint64_t(hi) - uint64_t(lo); span < a.size()) {
                keys = {lo}; sigma = int(span) + 1;
            }
        }
        if (!sigma) {
            keys = a;
            ranges::sort(keys, less<>{});
            auto eq = [](const K& x, const K& y) { return !(x < y || y < x); };
            keys.erase(ranges::unique(keys, eq).begin(), keys.end());
            sigma = keys.size();
        }
        total.reserve(a.size() + 1);
        for (const T& v : w) total.push_back(Op(total.back(), v));
        auto item = [&](const K& x, const T& v) { return pair{cut(x), v}; };
        auto cur = views::zip_transform(item, a, w) | ranges::to<vector>();
        auto next = cur;
        for (int width = bit_width(unsigned(sigma - 1)); width; ) {
            width = (width - 1) / bits * bits;
            auto digit = [&](const auto& kv) { return (kv.first >> width) & (B - 1); };
            auto& h = levels.emplace_back();
            h.blocks.resize(a.size() / 64 + 1);
            for (auto [i, kv] : cur | views::enumerate)
                if (int d = digit(kv); d + 1 < B) h.blocks[i / 64][d].mask |= 1ULL << (i % 64);
            for (auto [d, p] : h.pref | views::enumerate | views::drop(1)) {
                for (auto& row : h.blocks) {
                    auto& [m, base] = row[d - 1];
                    if (d > 1) m |= row[d - 2].mask;
                    base = exchange(h.start[d], h.start[d] + popcount(m));
                }
                if (d > ((sigma - 1) >> width)) continue;
                p.reserve(size_t(h.start[d]) + 1);
                p.push_back(e);
                for (auto [row, chunk] : views::zip(h.blocks, cur | views::chunk(64)))
                    for (auto m = row[d - 1].mask; m; m &= m - 1)
                        p.push_back(Op(p.back(), chunk[countr_zero(m)].second));
            }
            auto head = h.start;
            for (auto& kv : cur) next[head[digit(kv)]++] = kv;
            cur.swap(next);
        }
    }
    T prod(int l, int r, const K& lo, const K& hi) const { return query(l, r, cut(lo), cut(hi)); }
    T prod_less(int l, int r, const K& hi) const { return query(l, r, 0, cut(hi)); }
    K kth(int l, int r, int k) const {
        assert(0 <= k && k < r - l);
        int x = 0;
        for (const auto& h : levels) {
            auto count = [&](int d) { return h.rank(d, r) - h.rank(d, l); };
            int d = 0;
            for (int b = B / 2; b; b /= 2) if (count(d + b) <= k) d += b;
            k -= count(d);
            l = h.down(d, l); r = h.down(d, r);
            x = x * B + d;
        }
        if constexpr (direct) if (keys.size() == 1) return K(uint64_t(keys[0]) + x);
        return keys[x];
    }
};
