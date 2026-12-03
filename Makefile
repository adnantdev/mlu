CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local
SRC = $(wildcard src/*.c)

all: mlu

mlu: $(SRC) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(SRC) -o mlu

test: mlu
	sh ./tests/run_tests.sh ./mlu

install: mlu
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp mlu $(DESTDIR)$(PREFIX)/bin/mlu

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/mlu

clean:
	rm -f mlu

.PHONY: all test install uninstall clean
