CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -pedantic -std=c11 -Iinclude
DBGFLAGS= -g3 -fsanitize=address,undefined -DDGRR_DEBUG
LDLIBS  = -lm

SRC      = src/main.c src/model.c src/train.c src/trace.c src/replay.c src/inspect.c
CORE_SRC = src/model.c src/train.c src/trace.c src/replay.c src/inspect.c
TEST_SRC = tests/test_runner.c tests/test_model.c tests/test_trace.c tests/test_replay.c tests/test_divergence.c

.PHONY: all debug test clean

all: dgrr

HDR      = $(wildcard include/*.h)

dgrr: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDLIBS)

debug: dgrr-debug

dgrr-debug: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(DBGFLAGS) $(SRC) -o $@ $(LDLIBS)

test: dgrr-tests
	./dgrr-tests

dgrr-tests: $(TEST_SRC) $(CORE_SRC) $(HDR) tests/test_runner.h
	$(CC) $(CFLAGS) -Itests $(TEST_SRC) $(CORE_SRC) -o $@ $(LDLIBS)

clean:
	rm -f dgrr dgrr-debug dgrr-tests
