# Bakugan: Battle Brawlers decompilation

A matching decompilation of *Bakugan: Battle Brawlers* for the Nintendo DS. Built with the original compiler, the source
reproduces the ROM byte for byte: all code and program data are in the source, the game's files (models, sounds, movies)
come from your own ROM.
The source code was written with AI assistance.

**No ROM and none of the game's files are included.** The font bitmaps are in the source, because they are part of the
program's own data. A few library and startup routines are kept as assembly. To build, you need your own dump of the game; see [INSTALL.md](INSTALL.md).

| Version | Game code | SHA-1 |
| --- | --- | --- |
| USA | `B6RE` | `dab7df53468533382d39631b488c491c7d1b78ca` |

## Progress
The section below is recorded from a build (`python3 tools/configure.py`):
`ninja report && python3 tools/progress.py update`.

### USA
<!-- progress:usa:start -->
![USA: function bytes by module](progress/usa/treemap.svg)

| Measure | Progress |
|---|---|
| Matched code | 100.00% (1,240,024 / 1,240,024 bytes) |
| Linked code (complete units) | 100.00% (1,240,024 bytes) |
| Overall accuracy (fuzzy) | 100.00% |
| Matched functions | 4,501 / 4,501 |
| Matched data | 100.00% (1,753,504 / 1,753,504 bytes) |
| Linked data (complete units) | 100.00% (1,753,504 bytes) |

All code is linked from this repository's source and the ROM matches byte for byte.

_Last updated 2026-12-30. Over time: [graph](progress/usa/progress.svg), [`progress/usa/history.csv`](progress/usa/history.csv)._
<!-- progress:usa:end -->

## Documentation
- [INSTALL.md](INSTALL.md): setting up and building
- [CONTRIBUTING.md](CONTRIBUTING.md): repository layout, naming and workflow
- [docs/codebase.md](docs/codebase.md): what is in each folder
- [docs/compiler.md](docs/compiler.md): how the compiler and flags were identified
- [docs/decompiling.md](docs/decompiling.md): workflow, and source patterns that matter for matching
- [docs/main_layout.md](docs/main_layout.md): address map of the main module
- [tools/README.md](tools/README.md): what each script in `tools/` does

## License
The code in this repository is under the [MIT License](LICENSE). It covers nothing of the game itself.

Built with [ds-decomp](https://github.com/AetiasHax/ds-decomp), Metrowerks CodeWarrior for DS run through
[wibo](https://github.com/decompals/wibo), and [objdiff](https://github.com/encounter/objdiff).
