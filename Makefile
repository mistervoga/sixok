CC ?= cc
CFLAGS ?= -O2 -g
CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Wformat=2 -Wshadow -Wconversion -Wmissing-prototypes
CPPFLAGS += -Isrc
PREFIX ?= $(HOME)/.local
MANDIR ?= $(PREFIX)/share/man

PKG_CFLAGS := $(shell pkg-config --cflags gpgme libxml-2.0 glib-2.0)
PKG_LIBS := $(shell pkg-config --libs gpgme libxml-2.0 glib-2.0)
SRC := $(wildcard src/*.c src/*/*.c)
OBJ := $(SRC:%.c=build/%.o)
TEST_OBJ := $(patsubst %.c,build/%.o,$(wildcard tests/*.c))

TESTS := test-docs test-run test-crypto test-workflow

.PHONY: all install uninstall clean test $(TESTS)
all: build/sixok

build/sixok: $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(PKG_LIBS)

build/test-helper: $(filter-out build/src/main.o,$(OBJ)) $(TEST_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(PKG_LIBS)

# Keep short symbol names (copy, append, ...) invisible to loaded libraries.
build/%.o: %.c Makefile
	@mkdir -p $(@D)
	$(CC) -D_GNU_SOURCE $(CPPFLAGS) $(PKG_CFLAGS) $(CFLAGS) -fvisibility=hidden -MMD -MP -c -o $@ $<

install: build/sixok
	install -Dm755 build/sixok $(DESTDIR)$(PREFIX)/bin/sixok
	install -Dm644 -t $(DESTDIR)$(MANDIR)/man1 man/sixok.1

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/sixok $(DESTDIR)$(MANDIR)/man1/sixok.1

# The test files are independent and run in parallel.
test: build/sixok build/test-helper
	$(MAKE) --no-print-directory -j4 -O $(TESTS)

$(TESTS): test-%: tests/%.py build/sixok build/test-helper
	python3 $<

clean:
	rm -rf build

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
