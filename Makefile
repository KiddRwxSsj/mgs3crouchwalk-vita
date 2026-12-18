.PHONY: test

test:
	python3 -B tests/test_tools.py
	@set -eu; tmp=$$(mktemp -d); \
	trap 'rm -f "$$tmp/test_pace"; rmdir "$$tmp"' EXIT; \
	$(CC) $(CFLAGS) -std=c11 -Wall -Wextra -Werror -Iplugin tests/test_pace.c -o "$$tmp/test_pace"; \
	"$$tmp/test_pace"
