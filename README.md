# Klonoa 2: Lunatea's Veil Decompilation

Matching decompilation project for Klonoa 2: Lunatea's Veil NTSC (`SLUS_201.51`).

This repository is a fork of [entriphy/kl2_lv_decomp](https://github.com/entriphy/kl2_lv_decomp), which
started the project and wrote the code inherited here. The fork continues the matching decompilation of
the NTSC-U executable: C and C++ that the original compiler turns into byte-identical code, function by
function. It is not a port.

Upstream's progress badge, kept for reference; it measures upstream, with upstream's own tooling, not
this fork:
![Upstream progress](https://img.shields.io/endpoint?url=https%3A%2F%2Fapi.decomp.klonoa.io%2Fbadge%2Flv)

## Contributing to this fork

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the
[GitHub Issues queue](https://github.com/SalustLab/klonoa2_decomp/issues). Reserve one translation
unit (TU) before editing. [AGENTS.md](AGENTS.md) is the canonical guide for humans and AI agents.
See [current counts and blockers](docs/status.md#baseline-and-current-numbers) for this fork.

To try one function on Linux or WSL 2, put [your own NTSC-U image](game/README.md) in `game/`,
check the [prerequisites](docs/toolchain.md#environment) and run from the repository root.

```sh
python3 tools/kl2.py setup
python3 tools/kl2.py check src/abe/ab_access.c -f abGetKlonoa --diff
python3 tools/kl2.py verify
python3 tools/kl2.py progress
```

The [matching tools](docs/matching.md) count functions recorded as EXACT without inline asm
in `tools/matched.tsv`. `verify` checks every entry against retail. The separate
[Phase 3A assembly build](docs/toolchain.md#phase-3a-assembly-build) uses BFD to rebuild the
executable locally from retail assembly and data. Neither workflow needs the Sony SDK.

## Research sources

See [docs/research.md](docs/research.md) for how we use auxiliary evidence.

Information relevant to reverse engineering and decompiling the game was retrieved from the following sources:
* Debug symbols from the Klonoa 2 executable from [Demo Disc 2.3](http://redump.org/disc/33890/), extracted using [ccc](https://github.com/chaoticgd/ccc). This includes information about functions, structs, classes, local/global variables, and filenames.
* The C# assembly (`Assembly-CSharp.dll`) from the Steam release of [Klonoa Phantasy Reverie Series](https://store.steampowered.com/app/1730680/Klonoa_Phantasy_Reverie_Series). This includes information about functions and structs that were not present in the demo version of the game.

The `ee-gcc 2.9-991111-01` compiler (available on [decomp.me](https://decomp.me)) seems to produce matching code most of the time, though it is not 100% certain if this was the compiler used to compile the game.

Support the series by purchasing & playing [Klonoa Phantasy Reverie Series](https://klonoa-at-blog.tumblr.com/post/145593146333/here-are-the-current-ways-you-can-officially)! :D

## Disclaimer
This repository does not contain any game assets, thus a legal copy of the game is required for this decompilation to work. Do not request for these files to be provided.

## Building the whole executable (upstream's CMake build)
**NOTE: This project is in VERY early stages and may fail to build.** This build needs the proprietary
Sony SDK and does not run without it; the fork's matching workflow above does not use it.

1. Setup environment:
    * Set the `SCESDK` environment variable to the root of the official PS2 SDK (usually `/usr/local/sce`). Download links to the SDK will not be provided in this repository.
2. Clone this repository:
    ```bash
    git clone https://github.com/entriphy/kl2_lv_decomp.git
    cd kl2_lv_decomp
    ```
3. Build the ELF file:
    ```bash
    cmake -Bbuild
    cd build
    make
    ```
4. The resulting ELF file will be named `kl2_lv_decomp.elf`. You can launch it with PCSX2 using the following command:
    ```bash
    pcsx2 -elf kl2_lv_decomp.elf <disc_image_file>
    ```

## Upstream progress

[Decompilation Progress](https://decomp.klonoa.io) (upstream)

[Decompilation Progress Sheet (old, upstream)](https://docs.google.com/spreadsheets/d/190e6yPZklUfM2ye2Pkpta4B5KNp9lJFB0Ldx90eCVzU/edit?usp=sharing)

## Other Tools
* [kl2_pine](https://github.com/entriphy/kl2_pine): Memory editor/visualizer for Klonoa 2 using [PINE](https://github.com/GovanifY/pine)
* [BinarySerializer.Klonoa](https://github.com/BinarySerializer/BinarySerializer.Klonoa): Serializes various file formats from Klonoa 2 (in addition to other Klonoa games)
* [klonoa2-tools](https://github.com/entriphy/klonoa2-tools): KLDATA unpacker and model extractor
* [spimdisasm](https://github.com/Decompollaborate/spimdisasm): MIPS disassembler
* [m2c](https://github.com/matt-kempster/m2c): MIPS decompiler
* [ghidra-emotionengine-reloaded](https://github.com/chaoticgd/ghidra-emotionengine-reloaded): Ghidra extension for Playstation 2 executables
