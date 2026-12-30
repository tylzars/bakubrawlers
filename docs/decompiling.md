# Decompiling
Compiler versions and flags: [compiler.md](compiler.md). Scripts: [tools/README.md](../tools/README.md).

## Workflow
- Every function and all data are in the source and match. A change has to keep it so: `ninja` builds the ROM and compares it
  with the original.
- To see the original code of a function, read the disassembly (`ninja dis` writes it to build/usa/asm/).
- tools/probe_compilers.py compares single functions: mark each one with `// PROBE: <symbol> <module> <address>`.
- When a change breaks the match, `ninja report` writes build/usa/report.json and tools/unmatched.py lists the functions that
  differ.
- A match masks relocated words, so a function can match and still call or read the wrong thing. tools/check_calls.py and
  tools/check_strings.py find that, and the linked ROM no longer matches.
- Before committing: `ninja check` passes, and tools/check_calls.py, check_strings.py and check_units.py report nothing.

## Units
- A unit is one source file with its address ranges (.text and its data sections) in the module's delinks.txt under
  config/usa/arm9/. Some file names come from the game's own texts; the others are chosen after what the file holds.
- A file defines its functions in address order. `tools/reorder_functions.py <unit> --write` puts them in that order, then
  `--fix-decls <unit>` until the file compiles.
- tools/link_check.py says what stops a unit from linking, tools/try_link.py links units and keeps those that leave the ROM
  matching, and tools/mark_complete.py adds or removes a unit's `complete` line.
- After a unit changed, `tools/sync_linked_symbols.py --write` brings the names in symbols.txt in line with the linked result.
- Three files in config/usa/arm9/ hold what the ranges cannot say: lcf_edits.txt (edits to the linker script) and
  force_active.txt (objects the linker keeps although nothing refers to them), both read by tools/lcf_force_active.py, and
  keep_multidef.txt (which copy of a shared inline function a file keeps, tools/demote_multidef.py).
- `main` stands apart from the rest of `Game.cpp` in the ROM. `GameMain.cpp` holds its place, and lcf_edits.txt puts the
  function there.

## Data
- Data goes into C as typed definitions (structs, arrays, `&Class::func` constants), no raw byte blobs.
- Data ranges in delinks.txt are written by `tools/data_ranges.py <unit> --write`, never by hand.
- The compiler sorts the objects of a file by size, and objects of equal size by where they are first declared. So the order
  of definitions and of `#include` lines can move data: build and compare after changing either.

## Source That Looks Odd
- Some statements look needless: a copy into a local of an enum type, a value that is set and never read, a cast that changes
  nothing, a table inside an inline function. The compiled code or the data order depends on them. Check the ROM after
  removing one.

## Asm
- A routine stays asm only where compiled code cannot give the bytes. The comment above it says why.

## Placeholders
- A member nobody could read yet is called `mUnk_<offset>`, a function `func_<address>`, data `data_<address>`. If you find out
  what one is, give it a name.

## When The Split Goes Wrong
- "dsd finds no function at 0x..": its analysis missed the called function, or took a loop head for one. The call targets then have
  rows in symbols.txt: give each its real size, and join one that is only a loop head to its function.
- The ROM links but differs: `python3 tools/diff_rom.py` names the first place.
