#include "cipher.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static const uint8_t test_key[CIPHER_BLOCK_SIZE] = {
    0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80
};

/* Process a flattened raster as the sequential PGM caller will. */
static void ecb_raster(uint8_t *pixels, size_t count, const uint8_t *key)
{
    for (size_t offset = 0; offset < count;) {
        size_t remaining = count - offset;
        size_t length = remaining < CIPHER_BLOCK_SIZE ? remaining : CIPHER_BLOCK_SIZE;
        cipher_ecb_block(pixels + offset, length, key);
        offset += length;
    }
}

static void known_and_repeated_blocks(void)
{
    const uint8_t plain[8] = {0, 255, 1, 254, 16, 32, 64, 128};
    const uint8_t expected[8] = {1, 253, 5, 246, 0, 0, 0, 0};
    uint8_t pixels[16];

    memcpy(pixels, plain, 8);
    memcpy(pixels + 8, plain, 8);
    ecb_raster(pixels, sizeof pixels, test_key);
    CHECK(memcmp(pixels, expected, 8) == 0);
    CHECK(memcmp(pixels + 8, expected, 8) == 0);
    ecb_raster(pixels, sizeof pixels, test_key);
    CHECK(memcmp(pixels, plain, 8) == 0);
    CHECK(memcmp(pixels + 8, plain, 8) == 0);
}

static void tails_and_rows(void)
{
    const uint8_t default_key[8] = {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0xBA, 0xBE};
    CHECK(memcmp(cipher_default_key, default_key, sizeof default_key) == 0);

    /* Width 5: block boundaries cross rows. Includes short and exact blocks. */
    for (size_t count = 0; count <= 20; ++count) {
        uint8_t pixels[22], original[22];
        for (size_t i = 0; i < sizeof pixels; ++i) {
            pixels[i] = (uint8_t)(i * 13);
        }
        memcpy(original, pixels, sizeof pixels);
        ecb_raster(pixels + 1, count, cipher_default_key);
        CHECK(pixels[0] == original[0] && pixels[count + 1] == original[count + 1]);
        for (size_t i = 0; i < count; ++i) {
            CHECK(pixels[i + 1] == (uint8_t)(original[i + 1] ^ default_key[i % 8]));
        }
        ecb_raster(pixels + 1, count, cipher_default_key);
        CHECK(memcmp(pixels, original, sizeof pixels) == 0);
    }
}

static void stream_reference_and_recovery(void)
{
    /* Four rows of five pixels: the PRNG sequence must continue across rows. */
    uint8_t original[20], expected[20], actual[20], repeat[20];
    CHECK(CIPHER_DEFAULT_SEED == 12345U);
    for (size_t i = 0; i < sizeof original; ++i) {
        original[i] = (uint8_t)(i * 13);
    }
    srand(12345U);
    for (size_t i = 0; i < sizeof original; ++i) {
        expected[i] = (uint8_t)(original[i] ^ (rand() % 256));
    }
    cipher_stream_seed(CIPHER_DEFAULT_SEED);
    for (size_t i = 0; i < sizeof original; ++i) {
        actual[i] = cipher_stream_pixel(original[i]);
    }
    CHECK(memcmp(actual, expected, sizeof actual) == 0);
    cipher_stream_seed(CIPHER_DEFAULT_SEED);
    for (size_t i = 0; i < sizeof original; ++i) {
        repeat[i] = cipher_stream_pixel(original[i]);
    }
    CHECK(memcmp(actual, repeat, sizeof actual) == 0);
    cipher_stream_seed(CIPHER_DEFAULT_SEED);
    for (size_t i = 0; i < sizeof original; ++i) {
        repeat[i] = cipher_stream_pixel(actual[i]);
    }
    CHECK(memcmp(repeat, original, sizeof original) == 0);
}

int main(void)
{
    known_and_repeated_blocks();
    puts("PASS: ECB known answer, repeated blocks and reversibility");
    tails_and_rows();
    puts("PASS: ECB lengths, tails, row crossings and default key");
    stream_reference_and_recovery();
    puts("PASS: stream reference, reproducibility and recovery");
    return EXIT_SUCCESS;
}
