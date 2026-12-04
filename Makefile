.DEFAULT_GOAL := all

CPPFLAGS += -Isrc -D_POSIX_C_SOURCE=200809L
CFLAGS ?= -O2
CFLAGS += -std=c17 -Wall -Wextra -Wpedantic

sources := $(shell find src -type f -name '*.c')
objects := $(patsubst src/%.c,build/c/%.o,$(sources))
dependencies := $(objects:.o=.d)

.PHONY: all clean
all: pager

pager: $(objects)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/c/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

clean:
	$(RM) pager $(objects) $(dependencies)

-include $(dependencies)

.PHONY: test
test: pager
	sh tests/run_cli_tests.sh
	python3 tests/run_simulation_tests.py
