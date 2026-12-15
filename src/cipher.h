#ifndef CIPHER_H
#define CIPHER_H

#include <stddef.h>
#include <stdint.h>

#define CIPHER_BLOCK_SIZE 8
#define CIPHER_DEFAULT_SEED 12345U

/* These transformations are educational and are not secure cryptography. */
extern const uint8_t cipher_default_key[CIPHER_BLOCK_SIZE];

/* Transform a full block or final prefix in place; length must be 0..8. */
void cipher_ecb_block(uint8_t *pixels, size_t length,
                      const uint8_t key[CIPHER_BLOCK_SIZE]);

/* The stream uses the global C PRNG. Seed once per complete transformation;
 * other calls to rand/srand will change its sequence. */
void cipher_stream_seed(unsigned int seed);
uint8_t cipher_stream_pixel(uint8_t pixel);

#endif
