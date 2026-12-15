# symmetric-cryptography-lab

An educational C11 project for visual symmetric cryptography with plain PGM (P2) images.

Build with `make`, using a C11 compiler and Make. Run:

```sh
./pgm-crypto input.pgm ecb-output.pgm stream-output.pgm
```

The input must be a P2 image with MaxVal 255. Both output paths must be new; existing files are never overwritten. The program reads the input once and writes both P2 images, using the assignment key `DE AD BE EF CA FE BA BE` and seed `12345`. It reports invalid input and I/O failures and attempts to remove outputs created during a failed run.

Run `make test` to build and run the module and CLI tests (Python 3 is also required for the integration tests).

The XOR transformations and C library PRNG are for education only; they are not suitable for protecting data. The stream uses the global PRNG state, and its sequence may differ between C library implementations.
