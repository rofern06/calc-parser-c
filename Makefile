CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11
LDLIBS  = -lm

calc: main.c
	$(CC) $(CFLAGS) -o calc main.c $(LDLIBS)

test: calc
	./tests/run_tests.sh

clean:
	rm -f calc

.PHONY: test clean
