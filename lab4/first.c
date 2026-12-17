#include "contracts.h"

int gcd(int a, int b)
{
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

float pi(int k)
{
    double sum = 0;
    for (int i = 0; i < k; ++i)
        sum += (i % 2 ? -1.0 : 1.0) / (2.0 * i + 1);
    return (float)(4 * sum);
}
