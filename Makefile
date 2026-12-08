CC ?= gcc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Iinclude -MMD
SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=build/%.o)
TESTS := $(patsubst tests/test_%.c,build/test_%,$(wildcard tests/test_*.c))

all: $(TESTS)

build:
	mkdir -p build

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_%: tests/test_%.c $(OBJS) | build
	$(CC) $(CFLAGS) $< $(OBJS) -o $@

test: all
	@fail=0; for t in $(TESTS); do echo "== $$t"; ./$$t || fail=1; done; exit $$fail

clean:
	rm -rf build

-include $(wildcard build/*.d)

.PHONY: all test clean
