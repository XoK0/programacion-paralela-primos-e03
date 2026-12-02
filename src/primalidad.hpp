#pragma once

#ifdef __CUDACC__
__host__ __device__
#endif
inline bool es_primo(int n) {
    if (n < 2) return false;
    if (n % 2 == 0) return n == 2;
    // Con n <= 1 000 000, d*d cabe en int.
    for (int d = 3; d * d <= n; d += 2) {
        if (n % d == 0) return false;
    }
    return true;
}
