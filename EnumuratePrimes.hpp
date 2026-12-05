using u32 = uint32_t;
using u16 = uint16_t;
using u8 = uint8_t;

// All primes <= n
// https://github.com/tatyam-prime/kyopro_library/edit/master/EnumuratePrimes.hpp
vector<u32> primes_upto(u32 n) {
    using namespace std;
    static constexpr int R[] = {1, 7, 11, 13, 17, 19, 23, 29};
    static constexpr auto small = [] {
        array<u16, 6542> a{};
        bool used[65536]{};
        for (int p = 2, k = 0; p < 65536; ++p)
            if (!used[p]) {
                a[k++] = p;
                for (int j = 2 * p; j < 65536; j += p) used[j] = true;
            }
        return a;
    }();
    static constexpr auto lut = [] {
        array<array<u8, 8>, 256> a{};
        for (int m = 0; m < 256; ++m)
            for (int j = 0, k = 0; j < 8; ++j)
                if (m >> j & 1) a[m][k++] = R[j];
        return a;
    }();
    if (n <= 65536) return {small.begin(), ranges::upper_bound(small, n)};

    constexpr int first = 65536 / 30, B = 16 * 7 * 11 * 13 * 17;
    int root = sqrt(n), groups = n / 30 + 1, width = min(B, groups - first);
    vector<u32> out(small.begin(), ranges::lower_bound(small, 30 * first));
    out.reserve(u32(n / (log(n) - 1.15)) + 32);
    vector<u8> pattern(width), buf(width + 2 * root);
    auto bits = buf.data() + root;  // padding lets us mark whole groups of 8
    for (int lo = first; lo < groups; lo += B) {
        int len = min(B, groups - lo);
        copy_n(pattern.data(), len, bits);
        for (int p : small) {
            if (p > root || p * (p / 30) >= lo + len) break;
            if (p < (lo == first ? 7 : 19)) continue;
            if (p == 19 && lo == first) copy_n(bits, len, pattern.data());
            int d[8], u = p % 30;
            u = u * u * u % 30;  // inverse of p modulo 30
            for (int j = 0; j < 8; ++j) d[j] = p * (u * R[j] % 30) / 30;
            for (int i = max(lo / p, p / 30) * p - lo; i < len; i += p)
                for (int j = 0; j < 8; ++j) bits[i + d[j]] |= 1 << j;
        }
        if (lo + len == groups) bits[len - 1] |= 255u << (upper_bound(R, R + 8, n % 30) - R);
        for (int i = 0; i < len; i += 256) {
            uint32_t tmp[2048];
            int k = 0;
            for (int j = i; j < min(i + 256, len); ++j) {
                unsigned m = 255 ^ bits[j];
                for (int t = 0; t < 8; ++t) tmp[k + t] = 30u * (lo + j) + lut[m][t];
                k += popcount(m);
            }
            out.insert(out.end(), tmp, tmp + k);
        }
    }
    return out;
}
