CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
BUILD_DIR ?= build
PGM_TEST = $(BUILD_DIR)/test_pgm
CIPHER_TEST = $(BUILD_DIR)/test_cipher

.PHONY: all test
all: $(PGM_TEST) $(CIPHER_TEST)

test: $(PGM_TEST) $(CIPHER_TEST)
	"$(PGM_TEST)"
	"$(CIPHER_TEST)"

$(PGM_TEST): src/pgm.c src/pgm.h tests/test_pgm.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/pgm.c tests/test_pgm.c $(LDLIBS) -o "$@"

$(CIPHER_TEST): src/cipher.c src/cipher.h tests/test_cipher.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/cipher.c tests/test_cipher.c $(LDLIBS) -o "$@"
