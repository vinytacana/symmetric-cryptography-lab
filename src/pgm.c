#include "pgm.h"

#include <stdbool.h>

static bool is_space(int ch)
{
    return ch == ' ' || ch == '\t' || ch == '\n' ||
           ch == '\r' || ch == '\v' || ch == '\f';
}

static int next_token(FILE *input)
{
    int ch = fgetc(input);

    while (is_space(ch) || ch == '#') {
        if (ch == '#') {
            do {
                ch = fgetc(input);
            } while (ch != '\r' && ch != '\n' && ch != EOF);
        } else {
            ch = fgetc(input);
        }
    }
    return ch;
}

static bool token_ended(FILE *input, int ch)
{
    /* Leave a comment marker for next_token to consume. */
    return !ferror(input) &&
           (ch == EOF || is_space(ch) || (ch == '#' && ungetc(ch, input) != EOF));
}

static bool read_decimal(FILE *input, int ch, size_t limit, size_t *value)
{
    size_t number = 0;

    if (ch < '0' || ch > '9') {
        return false;
    }
    do {
        size_t digit = (size_t)(ch - '0');

        if (number > limit / 10 || (number == limit / 10 && digit > limit % 10)) {
            return false;
        }
        number = number * 10 + digit;
        ch = fgetc(input);
    } while (ch >= '0' && ch <= '9');

    if (!token_ended(input, ch)) {
        return false;
    }
    *value = number;
    return true;
}

static bool valid_dimensions(size_t width, size_t height)
{
    return width > 0 && height > 0 && width <= SIZE_MAX / height;
}

PgmStatus pgm_read_header(FILE *input, PgmHeader *header)
{
    size_t width;
    size_t height;
    size_t max_value;

    if (fgetc(input) != 'P' || fgetc(input) != '2' ||
        !token_ended(input, fgetc(input)) ||
        !read_decimal(input, next_token(input), SIZE_MAX, &width) ||
        !read_decimal(input, next_token(input), SIZE_MAX, &height) ||
        !read_decimal(input, next_token(input), UINT8_MAX, &max_value) ||
        max_value != UINT8_MAX || !valid_dimensions(width, height)) {
        return ferror(input) ? PGM_IO_ERROR : PGM_INVALID_HEADER;
    }

    *header = (PgmHeader){width, height, width * height};
    return PGM_OK;
}

PgmStatus pgm_read_pixel(FILE *input, uint8_t *pixel)
{
    int ch = next_token(input);
    size_t value;

    if (ch == EOF) {
        return ferror(input) ? PGM_IO_ERROR : PGM_MISSING_PIXEL;
    }
    if (!read_decimal(input, ch, UINT8_MAX, &value)) {
        return ferror(input) ? PGM_IO_ERROR : PGM_INVALID_PIXEL;
    }

    *pixel = (uint8_t)value;
    return PGM_OK;
}

PgmStatus pgm_read_end(FILE *input)
{
    int ch = next_token(input);

    if (ferror(input)) {
        return PGM_IO_ERROR;
    }
    return ch == EOF ? PGM_OK : PGM_EXTRA_DATA;
}

PgmStatus pgm_write_header(FILE *output, size_t width, size_t height)
{
    if (!valid_dimensions(width, height)) {
        return PGM_INVALID_HEADER;
    }
    return fprintf(output, "P2\n%zu %zu\n255\n", width, height) < 0
        ? PGM_IO_ERROR : PGM_OK;
}

PgmStatus pgm_write_pixel(FILE *output, uint8_t pixel)
{
    return fprintf(output, "%u\n", (unsigned int)pixel) < 0
        ? PGM_IO_ERROR : PGM_OK;
}
