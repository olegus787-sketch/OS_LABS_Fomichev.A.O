#define _GNU_SOURCE
#include <pthread.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#define MAX_THREADS 1024
#define MAX_SIZE 50000000
#define PRINT(s) write_all(s, sizeof(s) - 1)
static void write_all(const char *s, size_t n);
typedef struct {
    int *a;
    int n;
} Part;

static Part parts[MAX_THREADS];
static pthread_t threads[MAX_THREADS];

static int number(const char *s, int limit) {
    int x = 0;
    while (*s) {
        if (*s < '0' || *s > '9') return 0;
        x = x * 10 + (*s++ - '0');
        if (x > limit) return 0;
    }
    return x;
}

static void output(long long x) {
    char buf[24];
    int i = sizeof(buf);
    do {
        buf[--i] = '0' + x % 10;
        x /= 10;
    } while (x);
    write_all(buf + i, sizeof(buf) - i);
}

static long long now(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) _exit(2);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

static int split(int *a, int n) {
    int pivot = a[(n - 1) / 2];
    int i = -1, j = n;
    for (;;) {
        do { ++i; } while (a[i] < pivot);
        do { --j; } while (a[j] > pivot);
        if (i >= j) return j + 1;
        int tmp = a[i];
        a[i] = a[j];
        a[j] = tmp;
    }
}

static void quicksort(int *a, int n) {
    while (n > 1) {
        int k = split(a, n);
        if (k < n - k) {
            quicksort(a, k);
            a += k;
            n -= k;
        } else {
            quicksort(a + k, n - k);
            n = k;
        }
    }
}

static void *worker(void *arg) {
    Part *p = arg;
    quicksort(p->a, p->n);
    return 0;
}

static int parallel(int *a, int n, int count) {
    parts[0] = (Part){a, n};
    for (int i = 1; i < count; ++i) {
        int largest = 0;
        for (int j = 1; j < i; ++j)
            if (parts[j].n > parts[largest].n) largest = j;
        Part *p = &parts[largest];
        int k = split(p->a, p->n);
        parts[i] = (Part){p->a + k, p->n - k};
        p->n = k;
    }

    int i = 1;
    for (; i < count; ++i)
        if (pthread_create(&threads[i], 0, worker, &parts[i])) break;
    if (i == count) worker(&parts[0]);
    for (int j = 1; j < i; ++j)
        if (pthread_join(threads[j], 0)) _exit(3);
    return i == count;
}

int main(int argc, char **argv) {
    if (argc != 4 || argv[1][0] != '-' || argv[1][1] != 't' || argv[1][2]) {
        PRINT("Usage: ./lab2 -t THREADS SIZE\n");
        return 1;
    }
    int count = number(argv[2], MAX_THREADS);
    int n = number(argv[3], MAX_SIZE);
    if (!count || count > n) {
        PRINT("Require 1 <= threads <= 1024 and threads <= size <= 50000000\n");
        return 1;
    }
    size_t bytes = 2 * (size_t)n * sizeof(int);
    int *a = mmap(0, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (a == MAP_FAILED) return 2;
    int *b = a + n;
    unsigned seed = 42;
    for (int i = 0; i < n; ++i) {
        seed = seed * 1664525u + 1013904223u;
        a[i] = b[i] = seed >> 1;
    }

    long long start = now();
    quicksort(a, n);
    long long seq = now() - start;
    start = now();
    if (!parallel(b, n, count)) {
        PRINT("pthread_create failed\n");
        return 3;
    }
    long long par = now() - start;
    for (int i = 0; i < n; ++i)
        if (a[i] != b[i] || (i && a[i-1] > a[i])) {
            PRINT("Check failed\n");
            return 4;
        }
    munmap(a, bytes);
    PRINT("seq_ns=");
    output(seq);
    PRINT(" par_ns=");
    output(par);
    PRINT(" OK\n");
    return 0;
}

static void write_all(const char *s, size_t n) {
    while (n > 0) {
        ssize_t written = write(STDOUT_FILENO, s, n);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) _exit(5);
        s += written;
        n -= written;
    }
}
