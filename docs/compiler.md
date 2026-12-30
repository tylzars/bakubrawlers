# Compiler

## Result
| Code | Compiler | Flags | Proof |
| --- | --- | --- | --- |
| Game code (`src/`) | 2.0/sp2p3 | `-O4,p -ipa file -inline on,noauto -enum int -char signed -str noreuse -RTTI off -Cpp_exceptions off` | every function and all data match |
| NitroSDK (`libs/nds/`) | 2.0/sp1p5 | `-O4,p -ipa file` | every function matches; cache functions rule out 2.0/base, `OSi_ReloadRomData` rules out sp1p6 and later |
| NitroSystem (`libs/nns/`) | 2.0/sp2p2 | `-O4,p -ipa file` | the animation code in ITCM needs sp2p2, the rest is the same with every 2.0 build |
| CRI audio (`libs/cri/`) | 2.0/sp1p5 | `-O4,p` | the same with every 2.0 build |
| C runtime (`libs/msl/`) | 2.0/sp1p5 | `-O4,p -ipa file -str reuse` | `WriteLongLongDigits` is shorter with 2.0/base to sp1p2 |
| Mobiclip (`Mobiclip.cpp`, `MobiclipFile.cpp`) | 2.0/sp2p3 | game code without `-ipa file` | matches |

`PATH_COMPILERS`, `PATH_DROP_FLAGS` and `PATH_ADD_FLAGS` in `tools/project.py` are the settings the build uses.

## Method
- Small functions are written as plain C or C++ and compiled with every installed build and flag set; a function
  matches when its bytes equal the ROM's with only relocated words masked (`tools/probe_compilers.py`).
- A miss that every build shares is a spelling of the source, not a compiler signal.
- Game code and each library are identified on their own: they are often built with different compilers.

## What Tells Them Apart
- 2.0 or 1.2: a 2.0 compiler writes a file's functions in definition order, a 1.2 compiler in reverse.
- A 64-bit product with a value whose high word is 0: 2.0/base to sp2 also multiply by that 0, sp2p2 and later do not.
  `RandomizePushOffsets` and `Push` match only with sp2p2 and later.
- Data sections: sp2p2 puts all constants of a file into one section, sorted by size. sp2p3 and sp2p4 share a section
  only between small objects and give each big table its own, as in `ScriptPlayer.cpp`.

## Flags
| Flag | Proof |
| --- | --- |
| `-O4,p` | `-O3,p` takes other registers, `-O4,s` keeps the singleton accessors out of line |
| `-ipa file` | statics of inline functions are shared by all modules; without it each file has its own copy |
| `-inline on,noauto` | `auto` inlines calls inside a file that the game makes |
| `-enum int` | the fields of `FSFile` that game code reads stand after two enum members |
| `-char signed` | `LoadEffectGroup` reads a plain `char` table with sign extension |
| `-str noreuse` | the game over scene has three copies of one path string |
| `-Cpp_exceptions off`, `-RTTI off` | `new` has no exception code; the word before a vtable's first function is 0 |
| `-interworking` | functions return with `bx lr`, never `mov pc, lr` |
| `-proc arm946e` | `arm9tdmi` has no `smulbb` |

## Not Separated
- Game code: 2.0/sp2p3 and sp2p4; sp2p3 is in use.
- NitroSDK: 2.0/sp1, sp1p2 and sp1p5; sp1p5 is in use.
- CRI audio: every 2.0 build; sp1p5 is in use.
