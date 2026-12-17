#include "contracts.h"

int gcd(int a, int b)
{
    for (int d = a < b ? a : b; d > 1; --d)
        if (a % d == 0 && b % d == 0)
            return d;
    return 1;
}

float pi(int k)
{
    double product = 2;
    for (int i = 0; i < k; ++i) {
        double n = 2.0 * (i + 1);
        product *= n * n / (n * n - 1);
    }
    return (float)product;
}
