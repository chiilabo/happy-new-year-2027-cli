CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra
PREFIX  ?= /usr/local
STD      = -std=gnu11

all: happy-new-year

run: happy-new-year
	./happy-new-year

happy-new-year: happy-new-year.c
	$(CC) $(STD) $(CFLAGS) -o $@ $< -lm

install: happy-new-year
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 happy-new-year $(DESTDIR)$(PREFIX)/bin

clean:
	rm -f happy-new-year

.PHONY: all run install clean
