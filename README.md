# symmetric-cryptography-lab

An educational C11 project for visual symmetric cryptography with plain PGM (P2) images.

Run `make test` with a C11 compiler and Make to build and test the PGM and cipher modules.

The XOR transformations and C library PRNG are for education only; they are not suitable for protecting data. The stream uses the global PRNG state, and its sequence may differ between C library implementations.
