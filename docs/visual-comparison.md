# Visual comparison

## Experiment

The input was `apollonian_gasket.ascii.pgm`, a 600 × 600 fractal from [John Burkardt's PGMA collection](https://people.sc.fsu.edu/~jburkardt/data/pgma/pgma.html). The [original P2 file](https://people.sc.fsu.edu/~jburkardt/data/pgma/apollonian_gasket.ascii.pgm) was used unchanged for both transformations. See the README for attribution, redistribution limitations and reproduction commands.

The CLI used the key `DE AD BE EF CA FE BA BE` and seed `12345`. The recorded run used GNU libc 2.43 and ImageMagick 7.1.2-36. The PGM files were converted to 8-bit grayscale PNG previews without resizing; the three 600 × 600 previews were also arranged side by side and labeled Original, ECB and Stream. ImageMagick's absolute error comparison found zero differing pixels between each PGM and its PNG. The previews were inspected as a rendered image; opening all three PGM files in a graphical viewer at the same scale remains a manual verification step.

| Image | Format | Dimensions | MaxVal | Samples | Observed sample range |
| --- | --- | --- | --- | --- | --- |
| Original | P2 | 600 × 600 | 255 | 360,000 | 52–255 |
| ECB | P2 | 600 × 600 | 255 | 360,000 | 0–255 |
| Stream | P2 | 600 × 600 | 255 | 360,000 | 0–255 |

An independent parser checked the magic, dimensions, MaxVal, exact count and range of all three files. All 360,000 ECB samples matched the corresponding original sample XORed with the appropriate key byte. The original and ECB output each contain 5,327 distinct aligned eight-pixel blocks; the stream output contains 45,000 in this run. These counts describe this particular image and run, not a proof of security.

## Observations and explanation

The original shows a large circle filled with nested circular outlines. In the ECB preview, those outlines are still recognizable, overlaid with pronounced vertical stripes. In the stream preview, the image looks like fine noise and the circular structure is not apparent at the inspected scale. The result need not be perfectly visible for every image or key.

**Why can ECB preserve the silhouette?** The same key byte is XORed with each corresponding position in every eight-pixel block. Consequently, equal aligned plaintext blocks always produce equal ciphertext blocks. Large repeated regions retain repetition and spatial boundaries; the fixed eight-position pattern also produces the visible stripes in this example. This is the assignment's simple XOR primitive in ECB, not AES.

**What breaks the visual determinism in the stream?** The stream applies a new PRNG-derived mask at each pixel, so identical pixels or blocks at different positions need not yield identical ciphertext. The mask sequence continues across rows. Reinitializing the same C library PRNG with the same seed repeats the sequence, so it does not provide fresh independent masks across runs.

Visual noise does not imply cryptographic security: `rand()` is not a cryptographically secure generator, the fixed seed repeats the keystream, and XORing two ciphertexts made with the same stream exposes the XOR of their plaintexts. Neither transformation authenticates the data. These results demonstrate image patterns, not production-grade encryption.
