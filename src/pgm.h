#ifndef PGM_H
#define PGM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    size_t width;
    size_t height;
    size_t pixel_count;
} PgmHeader;

typedef enum {
    PGM_OK,
    PGM_INVALID_HEADER,
    PGM_INVALID_PIXEL,
    PGM_MISSING_PIXEL,
    PGM_EXTRA_DATA,
    PGM_IO_ERROR
} PgmStatus;

/* Read a header, then exactly pixel_count pixels, then check the end. */
PgmStatus pgm_read_header(FILE *input, PgmHeader *header);
PgmStatus pgm_read_pixel(FILE *input, uint8_t *pixel);
PgmStatus pgm_read_end(FILE *input);

/* Write a header followed by width * height calls to pgm_write_pixel.
 * Callers own the streams and must check flushing or closing for errors.
 */
PgmStatus pgm_write_header(FILE *output, size_t width, size_t height);
PgmStatus pgm_write_pixel(FILE *output, uint8_t pixel);

#endif
