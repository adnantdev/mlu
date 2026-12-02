CC     ?= cc
CFLAGS ?= -O2 -Wall -Wextra
PREFIX ?= /usr/local

all: mlu

mlu: src/mlu.c
	$(CC) $(CFLAGS) src/mlu.c -o mlu

test: mlu
	./tests/run_tests.sh ./mlu

install: mlu
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	cp mlu $(DESTDIR)$(PREFIX)/bin/mlu

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/mlu

clean:
	rm -f mlu

.PHONY: all test install uninstall clean
