CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror

all: linked dynamic libfirst.so libsecond.so

lib%.so: %.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared $< -o $@

linked: linked.c io.c contracts.h libfirst.so
	$(CC) $(CFLAGS) linked.c io.c -L. -lfirst -Wl,-rpath,'$$ORIGIN' -o $@

dynamic: dynamic.c io.c contracts.h | libfirst.so libsecond.so
	$(CC) $(CFLAGS) dynamic.c io.c -ldl -o $@

test: all
	python3 test.py

trace: all
	printf '1 48 18\n2 5\n' | strace -o linked.txt -e trace=openat,mmap,munmap,write ./linked
	printf '1 48 18\n2 5\n0\n1 48 18\n2 5\n0\n2 5\n' | strace -o dynamic.txt -e trace=openat,mmap,munmap,write ./dynamic

clean:
	rm -f linked dynamic libfirst.so libsecond.so linked.txt dynamic.txt

.PHONY: all clean test trace
