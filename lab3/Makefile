CC = cc
CPPFLAGS = -D_GNU_SOURCE
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2

lab3: parent.c child.c ipc.c io.c ipc.h io.h
	$(CC) $(CPPFLAGS) $(CFLAGS) parent.c child.c ipc.c io.c -o $@ -pthread -lrt

test: lab3
	python3 test.py

trace: lab3
	printf 'trace-first.txt\ntrace-second.txt\nLinux\nПривет\n' | strace -f -yy -o trace.txt -e trace=openat,ftruncate,mmap,munmap,unlink,link,futex,close ./lab3
	grep -E '/dev/shm|futex' trace.txt

clean:
	$(RM) lab3

.PHONY: clean test trace
