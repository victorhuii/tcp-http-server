CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Werror
all: build/server
build/server: src/server.c src/gzip.c src/gzip.h
	mkdir -p build
	$(CC) $(CFLAGS) -pthread src/server.c src/gzip.c -o $@
test: all
	python3 -m unittest discover -s tests -v
clean:
	rm -rf build
.PHONY: all test clean
