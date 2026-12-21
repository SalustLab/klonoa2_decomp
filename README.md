# Klonoa 2: Lunatea's Veil Decompilation

This fork of [entriphy/kl2_lv_decomp](https://github.com/entriphy/kl2_lv_decomp) continues the matching
decompilation of the NTSC-U PS2 executable (`SLUS_201.51`). We reconstruct each function in C or C++
so it compiles to the original machine code byte for byte, without porting the game to another platform.

[![Matched code bytes and functions](https://raw.githubusercontent.com/SalustLab/klonoa2_decomp/badges/progress-card.svg)](docs/status.md#baseline-and-current-numbers)

![Code Bytes](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Fbytes.json)
![Functions](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Ffunctions.json)
![TUs](https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Ftus.json)
[![Contributor checks](https://github.com/SalustLab/klonoa2_decomp/actions/workflows/contributor-checks.yml/badge.svg?event=pull_request)](https://github.com/SalustLab/klonoa2_decomp/actions/workflows/contributor-checks.yml)

## Contributing

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and [AGENTS.md](AGENTS.md), the shared guide for
humans and AI agents. Pick one translation unit (TU) from the
[ready issues](https://github.com/SalustLab/klonoa2_decomp/issues?q=is%3Aissue%20is%3Aopen%20label%3Aready),
comment on the issue and wait for a maintainer to confirm your reservation before editing.

### Quickstart for Linux and WSL 2

**No Sony SDK required.** Check the [prerequisites](docs/toolchain.md#environment), put
[your own NTSC-U disc image](game/README.md) in `game/` and run these commands from the repository root.

```sh
python3 tools/kl2.py setup
python3 tools/kl2.py check src/abe/ab_access.c -f abGetKlonoa --diff
python3 tools/kl2.py verify
python3 tools/kl2.py progress
```

## How matching works

The [matching tools](docs/matching.md) record only `EXACT` functions without inline assembly in
[`tools/matched.tsv`](tools/matched.tsv). Run `verify` to recompile every recorded match and compare
it with the retail executable. The card shows the share of mapped code bytes these functions cover.
The TUs badge counts source files with at least one match out of all `.c` and `.cc` files in `src/`.

The separate [Phase 3A assembly build](docs/toolchain.md#phase-3a-assembly-build) uses BFD to rebuild
the executable locally from retail assembly and data. It also runs without the Sony SDK.

## Research sources and upstream credits

Our [research notes](docs/research.md) explain how we use two sources alongside the retail executable.

* [Demo Disc 2.3](http://redump.org/disc/33890/) contains debug symbols extracted with
  [ccc](https://github.com/chaoticgd/ccc). They identify functions, types, variables and source files.
* The Steam release of [Klonoa Phantasy Reverie Series](https://store.steampowered.com/app/1730680/Klonoa_Phantasy_Reverie_Series)
  includes functions and structures missing from the demo in `Assembly-CSharp.dll`.

We use `ee-gcc 2.9-991111-01`, also available on [decomp.me](https://decomp.me). It produces matching
code for many functions. The exact compiler used for the retail game remains unconfirmed.

Support the series by purchasing & playing [Klonoa Phantasy Reverie Series](https://klonoa-at-blog.tumblr.com/post/145593146333/here-are-the-current-ways-you-can-officially)! :D

### Upstream progress (reference only)

[entriphy/kl2_lv_decomp](https://github.com/entriphy/kl2_lv_decomp) started the project and wrote
the original code. This badge and the [progress tracker](https://decomp.klonoa.io) show upstream's
own measurements. The [old progress sheet](https://docs.google.com/spreadsheets/d/190e6yPZklUfM2ye2Pkpta4B5KNp9lJFB0Ldx90eCVzU/edit?usp=sharing)
also belongs to upstream.

![Upstream progress](https://img.shields.io/endpoint?url=https%3A%2F%2Fapi.decomp.klonoa.io%2Fbadge%2Flv)

## Other Tools
* [kl2_pine](https://github.com/entriphy/kl2_pine): Memory editor/visualizer for Klonoa 2 using [PINE](https://github.com/GovanifY/pine)
* [BinarySerializer.Klonoa](https://github.com/BinarySerializer/BinarySerializer.Klonoa): Serializes various file formats from Klonoa 2 (in addition to other Klonoa games)
* [klonoa2-tools](https://github.com/entriphy/klonoa2-tools): KLDATA unpacker and model extractor
* [spimdisasm](https://github.com/Decompollaborate/spimdisasm): MIPS disassembler
* [m2c](https://github.com/matt-kempster/m2c): MIPS decompiler
* [ghidra-emotionengine-reloaded](https://github.com/chaoticgd/ghidra-emotionengine-reloaded): Ghidra extension for Playstation 2 executables

## Disclaimer
This repository does not contain any game assets, thus a legal copy of the game is required for this decompilation to work. Do not request for these files to be provided.

<details>
<summary>Legacy whole-executable build (upstream CMake and Sony SDK)</summary>

This early build requires the proprietary Sony SDK and may fail to compile.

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

</details>
