# game/

Put your own disc image of Klonoa 2: Lunatea's Veil (NTSC-U, SLUS-20151) here as the only `*.iso`
file, then run `tools/kl2.py setup`. It extracts the retail executable to `game/SLUS_201.51` and
refuses any file whose SHA-1 is not `8c44fae1ded2a5b9a8a702ae9fdc5cc156210745`.

Everything in this directory except this README is ignored by Git. Never commit disc images,
executables or data extracted from them.
