# Symmetric cryptography lab

A C11 visual experiment comparing an eight-byte XOR block transformation in ECB mode with a simulated stream cipher over ASCII PGM images. **Both transformations are educational and must not be used to protect data.**

## Build and test

Requirements: a C11 compiler and Make. Python 3 is also required to run the integration tests.

```sh
make
make test
```

## Usage

```sh
./pgm-crypto input.pgm ecb-output.pgm stream-output.pgm
```

The input must be a plain PGM (`P2`) with MaxVal 255. The two output paths must not already exist; the program preserves the input and refuses to overwrite existing files. It reads the input once, checks the header and raster, and writes two P2 images with the original dimensions and sample count. Errors are reported on standard error; on handled failures the program attempts to remove outputs it created.

The ECB experiment uses the assignment's eight-byte key `DE AD BE EF CA FE BA BE`. The simulated stream initializes `srand(12345)` once and applies one `rand() % 256` byte per pixel. Its sequence depends on the C library implementation; rerunning with the same seed and library reproduces it.

## Reproduce the visual experiment

The source is [`apollonian_gasket.ascii.pgm`](https://people.sc.fsu.edu/~jburkardt/data/pgma/apollonian_gasket.ascii.pgm), from John Burkardt's [PGMA collection](https://people.sc.fsu.edu/~jburkardt/data/pgma/pgma.html), the collection specified in the assignment. The collection describes its data files as distributed under GNU LGPL, but does not state the version and its linked license text returned 404 when checked. The source image and derived images are therefore not included pending clarification of the exact redistribution terms; download and generate them locally.

From the repository root, on a system with `curl`, ImageMagick 7 (`magick`), and the DejaVu Sans font:

```sh
make
mkdir -p build/visual-comparison
curl -fL https://people.sc.fsu.edu/~jburkardt/data/pgma/apollonian_gasket.ascii.pgm -o build/visual-comparison/original.pgm
sha256sum build/visual-comparison/original.pgm
./pgm-crypto build/visual-comparison/original.pgm build/visual-comparison/ecb.pgm build/visual-comparison/stream.pgm
magick build/visual-comparison/original.pgm -depth 8 build/visual-comparison/original.png
magick build/visual-comparison/ecb.pgm -depth 8 build/visual-comparison/ecb.png
magick build/visual-comparison/stream.pgm -depth 8 build/visual-comparison/stream.png
magick montage -font DejaVu-Sans -pointsize 22 -background white -fill black \
  -label Original build/visual-comparison/original.png \
  -label ECB build/visual-comparison/ecb.png \
  -label Stream build/visual-comparison/stream.png \
  -tile 3x1 -geometry +4+4 build/visual-comparison/labeled-comparison.png
```

The source SHA-256 in the recorded experiment was `c713a5926a42b6f9d90ac7d195860643171735a435d3c9dda28faaa089837015`. Check the printed hash before comparing results. The command refuses to replace existing PGM outputs; choose a fresh directory for another run.

For visual verification, open the **three PGM files** in a PGM-capable graphical viewer, for example on Linux:

```sh
xdg-open build/visual-comparison/original.pgm
xdg-open build/visual-comparison/ecb.pgm
xdg-open build/visual-comparison/stream.pgm
```

Use the same zoom, such as 100%, for all three. The labeled PNG montage is a convenience preview; the PGM files are the actual input and outputs. See the [experiment report](docs/visual-comparison.md) for the observed results, interpretation, validation and limitations.

## Security and limitations

The static XOR key exposes repetition and can be recovered from known plaintext. The simulated stream uses the predictable C library PRNG, a fixed public seed, no nonce and no authentication. Noise-like output alone does not establish secrecy or integrity. Use established authenticated encryption for real data. The program supports only P2 inputs with MaxVal 255, and cleanup cannot run after abrupt termination.
