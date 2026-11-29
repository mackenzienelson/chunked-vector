CC     = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -O2 -g

test: vectorlib.c vectorlib.h driver.c
	$(CC) $(CFLAGS) vectorlib.c driver.c -o test

check: test
	./test

valgrind: test
	./grade_valgrind.sh

clean:
	rm -f test

.PHONY: check valgrind clean
