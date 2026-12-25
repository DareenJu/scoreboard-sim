# Convenience build for Linux/macOS/MinGW. The official build is the Visual Studio project (see README).
CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra
SRC = $(wildcard src/*.c)

sim: $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) -o sim $(SRC)

test: sim
	./run_tests.sh ./sim

clean:
	rm -rf sim out
.PHONY: test clean
