CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
BUILD_DIR ?= build
PGM_TEST = $(BUILD_DIR)/test_pgm

.PHONY: all test
all: $(PGM_TEST)

test: $(PGM_TEST)
	"$(PGM_TEST)"

$(PGM_TEST): src/pgm.c src/pgm.h tests/test_pgm.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/pgm.c tests/test_pgm.c $(LDLIBS) -o "$@"
