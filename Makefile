# sdk
#   make test   host-side unit tests of the sticky_ui helpers

test: build/test_sticky_ui
	./build/test_sticky_ui

build/test_sticky_ui: test/test_sticky_ui.c src/sticky_ui.c include/sticky_ui.h include/sticky_api.h
	@mkdir -p build
	cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -g -Iinclude -o $@ test/test_sticky_ui.c src/sticky_ui.c

.PHONY: test
