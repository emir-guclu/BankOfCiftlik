CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Iinclude

MAIN_SRC = $(wildcard src/*.c)
LIB_SRC = $(filter-out src/main.c,$(MAIN_SRC))
UNIT_TESTS = $(wildcard tests/unit/test_*.c)
UNIT_BINS = $(patsubst tests/unit/%.c,build/%,$(UNIT_TESTS))

all: build/bank

build/bank: $(MAIN_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(MAIN_SRC) -o build/bank

build/%: tests/unit/%.c $(LIB_SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $< $(LIB_SRC) -o $@

test: build/bank $(UNIT_BINS)
	for t in $(UNIT_BINS); do ./$$t || exit 1; done
	python3 -m unittest discover -s tests/system -v

clean:
	rm -rf build

.PHONY: all test clean
