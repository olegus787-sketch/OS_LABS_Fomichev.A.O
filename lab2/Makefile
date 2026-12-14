lab2: main.c
	gcc -std=c11 -O2 -Wall -Wextra -pthread main.c -o lab2

trace: lab2
	strace -f -e trace=clone,clone3,futex -o trace.txt ./lab2 -t 4 2000000
	cat trace.txt

clean:
	rm -f lab2 trace.txt
