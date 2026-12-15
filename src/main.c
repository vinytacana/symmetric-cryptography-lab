#include "cipher.h"
#include "pgm.h"

#include <stdio.h>
#include <stdlib.h>

static const char *status_message(PgmStatus status)
{
    switch (status) {
    case PGM_INVALID_HEADER: return "invalid P2 header or dimensions";
    case PGM_INVALID_PIXEL: return "invalid or out-of-range pixel";
    case PGM_MISSING_PIXEL: return "missing pixel data";
    case PGM_EXTRA_DATA: return "extra data after the raster";
    case PGM_IO_ERROR: return "file I/O error";
    case PGM_OK: return "success";
    }
    return "unknown error";
}

static int write_block(FILE *output, uint8_t *block, size_t length)
{
    cipher_ecb_block(block, length, cipher_default_key);
    for (size_t i = 0; i < length; ++i) {
        if (pgm_write_pixel(output, block[i]) != PGM_OK) return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    FILE *input = NULL, *ecb = NULL, *stream = NULL;
    int ecb_created = 0, stream_created = 0, failed = 1;
    uint8_t block[CIPHER_BLOCK_SIZE];
    size_t used = 0;
    PgmHeader header;
    PgmStatus status;

    if (argc != 4) {
        fprintf(stderr, "Usage: %s <input.pgm> <ecb-output.pgm> <stream-output.pgm>\n", argv[0]);
        return EXIT_FAILURE;
    }
    input = fopen(argv[1], "r");
    if (!input) {
        fprintf(stderr, "Cannot open input '%s'\n", argv[1]);
        goto done;
    }
    status = pgm_read_header(input, &header);
    if (status != PGM_OK) {
        fprintf(stderr, "Input '%s': %s\n", argv[1], status_message(status));
        goto done;
    }
    ecb = fopen(argv[2], "wx");
    if (!ecb) {
        fprintf(stderr, "Cannot create ECB output '%s' (it may already exist)\n", argv[2]);
        goto done;
    }
    ecb_created = 1;
    stream = fopen(argv[3], "wx");
    if (!stream) {
        fprintf(stderr, "Cannot create stream output '%s' (it may already exist)\n", argv[3]);
        goto done;
    }
    stream_created = 1;
    if (pgm_write_header(ecb, header.width, header.height) != PGM_OK ||
        pgm_write_header(stream, header.width, header.height) != PGM_OK) {
        fprintf(stderr, "Cannot write output headers\n");
        goto done;
    }
    cipher_stream_seed(CIPHER_DEFAULT_SEED);
    for (size_t i = 0; i < header.pixel_count; ++i) {
        uint8_t pixel;
        status = pgm_read_pixel(input, &pixel);
        if (status != PGM_OK) {
            fprintf(stderr, "Input '%s': %s\n", argv[1], status_message(status));
            goto done;
        }
        if (pgm_write_pixel(stream, cipher_stream_pixel(pixel)) != PGM_OK) {
            fprintf(stderr, "Cannot write stream output '%s'\n", argv[3]);
            goto done;
        }
        block[used++] = pixel;
        if (used == CIPHER_BLOCK_SIZE) {
            if (!write_block(ecb, block, used)) {
                fprintf(stderr, "Cannot write ECB output '%s'\n", argv[2]);
                goto done;
            }
            used = 0;
        }
    }
    status = pgm_read_end(input);
    if (status != PGM_OK) {
        fprintf(stderr, "Input '%s': %s\n", argv[1], status_message(status));
        goto done;
    }
    if (used && !write_block(ecb, block, used)) {
        fprintf(stderr, "Cannot write ECB output '%s'\n", argv[2]);
        goto done;
    }
    failed = 0;

done:
    if (input && fclose(input) != 0) {
        fprintf(stderr, "Cannot close input '%s'\n", argv[1]);
        failed = 1;
    }
    if (ecb && fclose(ecb) != 0) {
        fprintf(stderr, "Cannot finish ECB output '%s'\n", argv[2]);
        failed = 1;
    }
    if (stream && fclose(stream) != 0) {
        fprintf(stderr, "Cannot finish stream output '%s'\n", argv[3]);
        failed = 1;
    }
    if (failed) {
        if (ecb_created && remove(argv[2]) != 0)
            fprintf(stderr, "Cannot remove partial output '%s'\n", argv[2]);
        if (stream_created && remove(argv[3]) != 0)
            fprintf(stderr, "Cannot remove partial output '%s'\n", argv[3]);
    }
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
