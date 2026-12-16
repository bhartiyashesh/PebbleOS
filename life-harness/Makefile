CC ?= cc
WARNINGS := -std=c11 -Wall -Wextra -Werror -Wconversion -pedantic

.PHONY: test
test:
	@set -eu; \
	binary=$$(mktemp ./tests/home.XXXXXX); \
	trap 'rm -f "$$binary"' EXIT; \
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -I. home.c tests/test_home.c $(LDFLAGS) -o "$$binary"; \
	"$$binary"
