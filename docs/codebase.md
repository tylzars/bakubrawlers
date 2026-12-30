# Codebase
What is where. How to work on it: [decompiling.md](decompiling.md); compiler versions and flags: [compiler.md](compiler.md);
the address map of the main module: [main_layout.md](main_layout.md).

## Top Level
- `src/`: the game, one folder for the main module and one for each overlay (code that is loaded only while it is needed).
- `include/`: the headers of the game, grouped by subject; `types.h` and `global.h` are shared by all of it.
- `libs/`: the libraries the game is linked with; each has its own `include/` and `src/`.
- `config/usa/`: for each module the symbols, the address ranges of the source files (`delinks.txt`) and the relocations.
- `tools/`: the scripts of the build and the checks. `extract/`: where your own copy of the game goes.

## Game
| Folder in `src/` | What it holds |
|---|---|
| `Main` | what is always loaded: `System`, `Graphics`, `Text`, `UI`, `Video`, `Scene`, `Game` and shared battle code in `Battle` |
| `00_NameEntry` | logo, title, options, name entry, attribute selection and credits |
| `01_Arena` | the arena and the selection of the field |
| `02_Tournament` | the tournament scenes |
| `03_Store` | the store scene |
| `04_Park` | the park and its menu |
| `05_Town` | the town map and the tutorial |
| `06_GameOver` | the game over scene |
| `07_Battle` | the battles: `Battle`, and the gimmicks of the fields in `Gimmick` |
| `08_Myroom` | the scenes of the player's room |

## Libraries
| Folder in `libs/` | What it is |
|---|---|
| `nds` | NitroSDK, one folder for each of its modules |
| `nns` | NitroSystem: 3D, sound, heaps, video memory managers |
| `cri` | CRI middleware: ADX and AHX audio, streams, file devices |
| `msl` | the C runtime library, with the soft-float and division routines written in assembly |
| `c`, `cpp` | the standard C and C++ headers |
