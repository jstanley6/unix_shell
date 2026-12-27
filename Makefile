CC ?= cc
CFLAGS ?= -std=gnu11 -O2 -Wall -Wextra
SOURCES := mssh.c alias/alias.c history/history.c linkedlist/linkedList.c linkedlist/listUtils.c pipes/pipes.c process/process.c tokenize/makeArgs.c utils/myUtils.c
HEADERS := $(wildcard alias/*.h history/*.h linkedlist/*.h pipes/*.h process/*.h tokenize/*.h utils/*.h)

.PHONY: all clean test
all: mssh

mssh: $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

test: mssh
	python3 tests/smoke.py ./mssh

clean:
	rm -f mssh
