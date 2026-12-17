#include "contracts.h"
#include <dlfcn.h>
#include <string.h>
#include <unistd.h>

static void *handle;
static int current;

static int report_error(const char *message)
{
    if (write(2, message, strlen(message)) < 0)
        return -1;
    return write(2, "\n", 1);
}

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
            report_error(message);
        if (next)
            dlclose(next);
        return -1;
    }
}

static int change(Gcd *divisor, Pi *number)
{
    if (load(1 - current, divisor, number) < 0)
        return 0;
    const char *name = current ? "Library 2\n" : "Library 1\n";
    return write(1, name, 10) == 10 ? 0 : -1;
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
