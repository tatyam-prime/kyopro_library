// merge two priority_queue s in optimal time : amortized O(log n) time
// https://github.com/tatyam-prime/kyopro_library/blob/master/MergePQ.hpp
template<class Q> void merge_heap(Q& dst, Q& src) {
    if (&dst == &src) return;
    struct A : Q { using Q::c; using Q::comp; };
    auto &a = dst.*&A::c, &b = src.*&A::c;
    if (a.size() < b.size()) a.swap(b);
    size_t n = a.size(), end = n + b.size();
    int k = bit_width(b.size());
    a.append_range(b | views::as_rvalue);
    b.clear();
    auto sift = [&, &cmp = dst.*&A::comp](size_t i, size_t j, size_t base) {
        for (; j < end; i = j, j = 2 * j + 1 - base) {
            if (j != base && j + 1 < end && cmp(a[j], a[j + 1])) ++j;
            if (!cmp(a[i], a[j])) break;
            swap(a[i], a[j]);
        }
    };
    for (size_t v = (n + 1) >> k; v <= end >> k; ++v) for (int h = bit_width(v); h--;) sift((v >> h) - 1, n, n);
    for (int d = 1; d < k; ++d) for (size_t i = end >> d; i >= (n + 1) >> d; --i) sift(i - 1, 2 * i - 1, 0);
}
