#include "pgm.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do {                                              \
    if (!(condition)) {                                                     \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition);       \
        exit(EXIT_FAILURE);                                                 \
    }                                                                       \
} while (0)

static FILE *fixture(const char *text)
{
    FILE *input = tmpfile();

    CHECK(input != NULL);
    CHECK(fputs(text, input) >= 0);
    CHECK(fseek(input, 0, SEEK_SET) == 0);
    return input;
}

static void round_trip(const char *text)
{
    const uint8_t expected[] = {0, 2, 127, 255, 10, 42};
    const char canonical[] = "P2\n3 2\n255\n0\n2\n127\n255\n10\n42\n";
    char bytes[sizeof canonical];
    PgmHeader header;
    FILE *input = fixture(text);
    FILE *output = tmpfile();

    CHECK(output != NULL);
    CHECK(pgm_read_header(input, &header) == PGM_OK);
    CHECK(header.width == 3 && header.height == 2);
    CHECK(header.pixel_count == sizeof expected);
    CHECK(pgm_write_header(output, header.width, header.height) == PGM_OK);
    for (size_t i = 0; i < header.pixel_count; ++i) {
        uint8_t pixel;

        CHECK(pgm_read_pixel(input, &pixel) == PGM_OK);
        CHECK(pixel == expected[i]);
        CHECK(pgm_write_pixel(output, pixel) == PGM_OK);
    }
    CHECK(pgm_read_end(input) == PGM_OK);
    CHECK(fclose(input) == 0);

    CHECK(fseek(output, 0, SEEK_SET) == 0);
    CHECK(fread(bytes, 1, sizeof bytes, output) == sizeof canonical - 1);
    CHECK(!ferror(output) && memcmp(bytes, canonical, sizeof canonical - 1) == 0);
    CHECK(fseek(output, 0, SEEK_SET) == 0);
    CHECK(pgm_read_header(output, &header) == PGM_OK);
    CHECK(header.width == 3 && header.height == 2);
    CHECK(header.pixel_count == sizeof expected);
    for (size_t i = 0; i < header.pixel_count; ++i) {
        uint8_t pixel;

        CHECK(pgm_read_pixel(output, &pixel) == PGM_OK);
        CHECK(pixel == expected[i]);
    }
    CHECK(pgm_read_end(output) == PGM_OK);
    CHECK(fclose(output) == 0);
}

static void expect_bad_header(const char *text)
{
    FILE *input = fixture(text);
    PgmHeader header;

    CHECK(pgm_read_header(input, &header) == PGM_INVALID_HEADER);
    CHECK(fclose(input) == 0);
}

static void invalid_headers(void)
{
    const char *invalid[] = {
        "", "P5\n1 1\n255\n0", "P20 1 1 255 0", "P2 1 1",
        "P2 0 1 255", "P2 1 0 255", "P2 -1 1 255", "P2 1x 1 255",
        "P2 1 1 254 0", "P2 1 1 256 0",
    };
    char text[sizeof(size_t) * CHAR_BIT + 32];
    FILE *output = tmpfile();

    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        expect_bad_header(invalid[i]);
    }
    CHECK(snprintf(text, sizeof text, "P2 %zu0 1 255", SIZE_MAX) > 0);
    expect_bad_header(text);
    CHECK(snprintf(text, sizeof text, "P2 %zu 2 255", SIZE_MAX) > 0);
    expect_bad_header(text);

    CHECK(output != NULL);
    CHECK(pgm_write_header(output, 0, 1) == PGM_INVALID_HEADER);
    CHECK(pgm_write_header(output, SIZE_MAX, 2) == PGM_INVALID_HEADER);
    CHECK(ftell(output) == 0);
    CHECK(fclose(output) == 0);
}

static void invalid_pixels(void)
{
    const char *invalid[] = {
        "P2 1 1 255 256", "P2 1 1 255 -1",
        "P2 1 1 255 15x", "P2 1 1 255 999999999999999999999999",
    };

    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        FILE *input = fixture(invalid[i]);
        PgmHeader header;
        uint8_t pixel;

        CHECK(pgm_read_header(input, &header) == PGM_OK);
        CHECK(pgm_read_pixel(input, &pixel) == PGM_INVALID_PIXEL);
        CHECK(fclose(input) == 0);
    }
}

static void raster_length(void)
{
    const char *extra[] = {"P2 1 1 255 42 99", "P2 1 1 255 42 junk"};
    PgmHeader header;
    uint8_t pixel;
    FILE *input = fixture("P2 2 1 255 42 # missing second pixel");

    CHECK(pgm_read_header(input, &header) == PGM_OK && header.pixel_count == 2);
    CHECK(pgm_read_pixel(input, &pixel) == PGM_OK && pixel == 42);
    CHECK(pgm_read_pixel(input, &pixel) == PGM_MISSING_PIXEL);
    CHECK(fclose(input) == 0);

    for (size_t i = 0; i < sizeof extra / sizeof extra[0]; ++i) {
        input = fixture(extra[i]);
        CHECK(pgm_read_header(input, &header) == PGM_OK && header.pixel_count == 1);
        CHECK(pgm_read_pixel(input, &pixel) == PGM_OK && pixel == 42);
        CHECK(pgm_read_end(input) == PGM_EXTRA_DATA);
        CHECK(fclose(input) == 0);
    }
}

int main(void)
{
    round_trip("P2\n3 2\n255\n0 2 127\n255 10 42\n");
    puts("PASS: valid P2 round trip");
    round_trip("P2\t# header\r3\v\n2\f255\r\n0 002# raster\n127\t255\n10 42 # end");
    puts("PASS: comments and mixed whitespace");
    invalid_headers();
    puts("PASS: invalid headers and dimension overflow");
    invalid_pixels();
    puts("PASS: invalid and out-of-range pixels");
    raster_length();
    puts("PASS: missing and extra raster data");
    return EXIT_SUCCESS;
}
