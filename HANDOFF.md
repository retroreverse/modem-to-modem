# games/modem-to-modem-dos: HANDOFF (2026-12-23)

Cheersoft Modem to Modem 1.0 for DOS (`CHRMTM.DLL`, dated 1996-01-16 18:31; The Major BBS 6.x / Worldgroup).

**Status: byte-identical.** `CHRMTM.DLL` is TLINK's own output, 7,829 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `c13aeb0d20cd916352e59b6605031d09241e8595e5528ee302dab0f8e8e2e4f5`.

    python3 build.py        # deletes obj/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against fresh extractions from both archives, then segment by segment

| Seg | Object | Kind | Bytes | Data diff | Relocs | Reloc diff |
|---|---|---|---|---|---|---|
| 1 | C0PHDLL (424), CHRMTM (3,248) | code | 3,672 | 0 | 317 | 0 |
| 2 | CHRMTM | data | 430 | 0 | 5 | 0 |
| 3 | C0PHDLL | data | 149 | 0 | 0 | 0 |
| 4 | C0PHDLL | stack | 0 | 0 | 0 | 0 |

Header and NE tables: 0 of 512 bytes differ.

## Archives (only read), in `2 Modules/Games/Modem To Modem/`, inner `CHRMTM.ZIP`

| Archive | `CHRMTM.DLL` | |
|---|---|---|
| `[fc935d]` | 1996-01-16, 7,829 bytes | **the target**; also gives the message file |
| `[14a8b5]` | the same file, byte for byte | later package (MSG and RLN of May 1996); MSG differs in phone numbers and default code |
| `[1c5ebf]` | 1994-05-20, 7,317 bytes | older version, not used |

The DLL carries Cheersoft's own name and phone numbers; there is no Elwynor text in it.

## Files

- `SRC/CHRMTM.C`, `SRC/CHRMTM.DEF`: the module, in C, no inline assembly.
- `SRC/LICENSE.H`: constants of the activation check. **Do not publish or commit it**, nor `make_activation_code()` in
  `CHRMTM.C`, nor `CHRMTM.DLL`, `ref/`, `obj/` (vendor files; the message file holds a default code).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `obj/` holds the last build and the link map.
- `tools/fdiff.py ref/CHRMTM.DLL` lists instruction differences; `tools/nedis.py` is the disassembler under it.

`CHRMTM.H` (message numbers) is made from the release's `CHRMTM.MSG` in each build.

## Toolchain (headless DOSBox Staging, kit mounted read-only; `build.py` checks the hashes)

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n` |
| Start-up object | Phar Lap 286 `BC3\LIB\C0PHDLL.OBJ` (`6a22aed8ab93`), the vendor's own |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches.
Other compiler or SDK versions were not tried.

## What is certain and what is not

The match proves code and data, not names, comments or layout. Spellings that follow the bytes: in `link_command` the
result of `find_user` is assigned inside the first `if` (a separate statement keeps it in DX, not on the stack), and
each refusal has its own `outprf` and `return`. The split of `LICENSE.H` into named groups is ours, and so is the
reading of its last three bytes as unused constants: no code refers to them.

## Found in the original, and kept

- An unregistered copy stops working on 1996-06-01: it shows "Old Version" and does not install its command.
- `strcpy(entered_code, stgopt(ACTCOD))`: the option takes 20 characters, the field has 10 bytes. Code of 14 or more
  characters runs into the pointer to the channel table.
- Start-up ends with `rstbtv()` with no `setbtv()` before it; `rstmbk()` was probably meant.
- `link_command` never calls `rstmbk()`, and answers 0 ("not mine") when a session starts, so the BBS goes on with the line.
- `link_hangup` reads `user[-1]` when the user asked for nobody. `links` is zeroed at start, so before a logon the
  partner is channel 0.
- The second key check (`NOACCS`) can never fail: the key was checked at the top, where a user without it gets no answer.
- The `flags` word of `struct link` is cleared at the start of a session, but never set or read.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing
committed.
