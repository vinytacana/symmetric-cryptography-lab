#include "cipher.h"

#include <stdlib.h>

const uint8_t cipher_default_key[CIPHER_BLOCK_SIZE] = {
    0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0xBA, 0xBE
};

void cipher_ecb_block(uint8_t *pixels, size_t length,
                      const uint8_t key[CIPHER_BLOCK_SIZE])
{
    for (size_t i = 0; i < length; ++i) {
        pixels[i] ^= key[i];
    }
}

void cipher_stream_seed(unsigned int seed)
{
    srand(seed);
}

uint8_t cipher_stream_pixel(uint8_t pixel)
{
    return (uint8_t)(pixel ^ (uint8_t)(rand() % 256));
}
