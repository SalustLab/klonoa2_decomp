<h1 align="center">Klonoa 2: Lunatea's Veil Decompilation</h1>

<p align="center">
  This fork of <a href="https://github.com/entriphy/kl2_lv_decomp">entriphy/kl2_lv_decomp</a> continues the matching
decompilation of the NTSC-U PS2 executable (<code>SLUS_201.51</code>). We reconstruct each function in C or C++
so it compiles to the original machine code byte for byte, without porting the game to another platform.
</p>

<p align="center">
  <a href="docs/toolchain.md#target-executable"><img src="docs/badges/platform.svg" alt="Platform: PlayStation 2"></a>
  <a href="game/README.md"><img src="docs/badges/region.svg" alt="Region: NTSC-U"></a>
  <a href="docs/toolchain.md#target-executable"><img src="docs/badges/executable.svg" alt="Executable: SLUS_201.51"></a>
  <a href="#how-matching-works"><img src="docs/badges/languages.svg" alt="Languages: C and C++"></a>
  <a href="LICENSE"><img src="docs/badges/licence.svg" alt="MIT licence for selected SalustLab tools and tests"></a>
  <a href="https://ko-fi.com/salustlab"><img src="docs/badges/ko-fi.svg" alt="Support on Ko-fi"></a>
</p>

<p align="center">
  <a href="docs/status.md#baseline-and-current-numbers"><img src="https://raw.githubusercontent.com/SalustLab/klonoa2_decomp/badges/progress-card.svg" width="860" alt="SalustLab matching progress by mapped code bytes and functions. See the current figures."></a>
</p>

<p align="center">
  <a href="docs/matching.md#metrics"><img src="https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Fbytes.json" alt="Code Bytes" /></a>
  <a href="tools/matched.tsv"><img src="https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Ffunctions.json" alt="Functions" /></a>
  <a href="src/"><img src="https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FSalustLab%2Fklonoa2_decomp%2Fbadges%2Ftus.json" alt="TUs" /></a>
</p>

<p align="center">
  <a href="#contributing">Contributing</a> ·
  <b><a href="#quickstart-for-linux-and-wsl-2">Quickstart</a></b> ·
  <a href="#how-matching-works">Matching</a> ·
  <a href="#research-sources">Research</a> ·
  <a href="#other-tools">Tools</a> ·
  <a href="#disclaimer">Disclaimer</a> ·
  <a href="#licence">Licence</a> ·
  <a href="#support">Support</a>
</p>

---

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

## Research sources

Our [research notes](docs/research.md) explain how we use two sources alongside the retail executable.

* [Demo Disc 2.3](http://redump.org/disc/33890/) contains debug symbols extracted with
  [ccc](https://github.com/chaoticgd/ccc). They identify functions, types, variables and source files.
* The Steam release of [Klonoa Phantasy Reverie Series](https://store.steampowered.com/app/1730680/Klonoa_Phantasy_Reverie_Series)
  includes functions and structures missing from the demo in `Assembly-CSharp.dll`.

We use `ee-gcc 2.9-991111-01`, also available on [decomp.me](https://decomp.me). It produces matching
code for many functions. The exact compiler used for the retail game remains unconfirmed.

Support the series by purchasing & playing [Klonoa Phantasy Reverie Series](https://klonoa-at-blog.tumblr.com/post/145593146333/here-are-the-current-ways-you-can-officially)! :D

## Other Tools
* [kl2_pine](https://github.com/entriphy/kl2_pine): Memory editor/visualizer for Klonoa 2 using [PINE](https://github.com/GovanifY/pine)
* [BinarySerializer.Klonoa](https://github.com/BinarySerializer/BinarySerializer.Klonoa): Serializes various file formats from Klonoa 2 (in addition to other Klonoa games)
* [klonoa2-tools](https://github.com/entriphy/klonoa2-tools): KLDATA unpacker and model extractor
* [spimdisasm](https://github.com/Decompollaborate/spimdisasm): MIPS disassembler
* [m2c](https://github.com/matt-kempster/m2c): MIPS decompiler
* [ghidra-emotionengine-reloaded](https://github.com/chaoticgd/ghidra-emotionengine-reloaded): Ghidra extension for Playstation 2 executables

## Disclaimer
This repository does not contain any game assets, thus a legal copy of the game is required for this decompilation to work. Do not request for these files to be provided.

## Licence

SalustLab's original Python tools and tests listed in [LICENSE](LICENSE) are available
under the [MIT licence](LICENSES/MIT.txt). This licence does not cover the reconstructed
game, upstream code or third-party material.

## Support

If you'd like to support SalustLab's work on this decompilation, you can
[buy me a coffee on Ko-fi](https://ko-fi.com/salustlab).
