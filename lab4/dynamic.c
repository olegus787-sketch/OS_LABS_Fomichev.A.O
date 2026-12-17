#include "contracts.h"
#include <dlfcn.h>
#include <string.h>
#include <unistd.h>

static void *handle;
static int current;

static int load(int index, Gcd *divisor, Pi *number)
{
    const char *paths[] = {"./libfirst.so", "./libsecond.so"};
    void *next = dlopen(paths[index], RTLD_NOW | RTLD_LOCAL);
    if (!next)
        goto error;

    Gcd g = (Gcd)dlsym(next, "gcd");
    if (!g)
        goto error;
    Pi p = (Pi)dlsym(next, "pi");
    if (!p)
        goto error;

    if (handle)
        dlclose(handle);
    handle = next;
    current = index;
    *divisor = g;
    *number = p;
    return 0;

error:
    {
        const char *message = dlerror();
        if (message)
            write(2, message, strlen(message));
        write(2, "\n", 1);
        if (next)
            dlclose(next);
        return -1;
    }
}

static int change(Gcd *divisor, Pi *number)
{
    if (load(1 - current, divisor, number) < 0)
        return -1;
    write(1, current ? "Library 2\n" : "Library 1\n", 10);
    return 0;
}

int main(void)
{
    Gcd divisor;
    Pi number;
    if (load(0, &divisor, &number) < 0)
        return 1;
    int status = run(divisor, number, change);
    dlclose(handle);
    return status;
}
