CFLAGS ?= -O2 -Wall -Wextra -Wpedantic
BUILD_DIR ?= build
PGM_TEST = $(BUILD_DIR)/test_pgm
CIPHER_TEST = $(BUILD_DIR)/test_cipher
CLI = pgm-crypto
STREAM_REFERENCE = $(BUILD_DIR)/stream_reference

.PHONY: all test
all: $(CLI)

test: $(PGM_TEST) $(CIPHER_TEST) $(CLI) $(STREAM_REFERENCE)
	"$(PGM_TEST)"
	"$(CIPHER_TEST)"
	python3 tests/test_cli.py "$(CLI)" "$(STREAM_REFERENCE)"

$(CLI): src/main.c src/pgm.c src/pgm.h src/cipher.c src/cipher.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/main.c src/pgm.c src/cipher.c $(LDLIBS) -o "$@"

$(STREAM_REFERENCE): tests/stream_reference.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(LDFLAGS) $< $(LDLIBS) -o "$@"

$(PGM_TEST): src/pgm.c src/pgm.h tests/test_pgm.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/pgm.c tests/test_pgm.c $(LDLIBS) -o "$@"

$(CIPHER_TEST): src/cipher.c src/cipher.h tests/test_cipher.c
	mkdir -p "$(BUILD_DIR)"
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Isrc $(LDFLAGS) src/cipher.c tests/test_cipher.c $(LDLIBS) -o "$@"
