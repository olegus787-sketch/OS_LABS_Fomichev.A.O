#ifndef CONTRACTS_H
#define CONTRACTS_H

int gcd(int a, int b);
float pi(int k);

typedef int (*Gcd)(int, int);
typedef float (*Pi)(int);

int run(Gcd divisor, Pi number, int (*change)(Gcd *, Pi *));

#endif
