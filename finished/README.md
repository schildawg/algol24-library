# finished

Documents whose work is done. They are kept rather than deleted because each
one records *why* a thing is the way it is, and that reasoning outlives the
decision — several of these were re-read months later to answer "was this
argued or assumed?"

Nothing here is current. For what the library is now, see `../CLAUDE.md`,
`../REFERENCE.md` and `../DEFECTS.md`.

| | What it asked for | What became of it |
| --- | --- | --- |
| `PROPOSAL-EXTENSION-FUNCTIONS.md` | a top-level routine callable on its first argument | **accepted**, shipped in compiler 0.1.5 as [FUN-015] and [EXP-022]; `strings` is built on it |
| `PROPOSAL-BITWISE-OPERATORS.md` | bit operations, which the language had none of | **accepted**, shipped in 0.1.6 as `&` `\|` `^` `~` `<<` `>>`; `graph`'s `alg_xor` was deleted, the native operator measuring four times faster |
| `PROPOSAL-NUMBER-FORMATTING.md` | `Str` with a decimal count, because a library cannot round correctly from `Str`'s own output | **accepted**, shipped in 0.1.6; both of its open questions resolved as the document suggested |
| `PLAN-STRINGS.md` | the `strings` unit's surface | **built**; its analysis missed that the core already had `ToUpper`/`ToLower`, which is recorded in the document and in `CLAUDE.md` |
| `SKETCH-STREAMING.md` | file handles, reading, writing, seeking, records | **built**, all five groups; group 5 was `Buffer.PutDouble`, which this library declined to write so the core could specify the representation |
| `PROPOSAL-REFLECTION.md` | one listable field table | **accepted and answered with far more** — six built-ins and a method, shipped in 0.3.1 [RT-031..RT-035]; this document's read-only boundary was reversed and it was wrong about it. The unit over them is `reflect`, library v0.2.0. The serializer it named is still unbuilt and is held in `NOTES-REFLECTION.md` §5, not here |
| `PROPOSAL-SHIM-RESOLUTION.md` | `ALGOL24_LIB` searched ahead of the installed library, so a project could test its own shims | **declined**, for a decision recorded in the compiler's own `finished/PROPOSAL-LIBRARY-PATH.md` — the language cannot read an environment variable. The gate was fixed here instead, by running the processor from a copy beside the local shims. ⚠️ Two of its statements were false and its Status block names them |

⚠️ **A DECLINED proposal belongs here as much as an accepted one.** This is
not a record of successes — `PROPOSAL-SHIM-RESOLUTION.md` was refused, and the
reasoning is worth more for it: the ground it was refused on is a constraint
the language carries permanently, and the next ask that wants an environment
variable needs to know it before it is written rather than after.

⚠️ **And a reply read from somebody's working tree is not a decision.** Two
of this library's proposals cited a core reply by filename — this one, and
`../PROPOSAL-TYPE-PARAMETERS.md`, which is still live. **Neither reply was ever
committed, and both files are now gone**, taking their answers with them; one
of the two answers had been acted on in `CLAUDE.md` as settled fact. Both
Status blocks now say so. ⚠️ **Cite a committed document, or quote the reply
into this repository where it cannot evaporate.**

⚠️ **A proposal here is not a record of what shipped.** Each says what this
library *asked for*; the compiler decided. Where the two differ the document
says so at the top, and `DEFECTS.md` carries the measurements taken after the
fact. `PROPOSAL-NUMBER-FORMATTING.md` also carries a correction to its own
evidence, which is worth knowing before quoting its tables.

`REPORT-CARRIERS.md` is a report made **to** this library rather than by it:
`prism`, 2026-12-15, that a `CriticalSection` did not keep two carriers apart.
Right on every point, and fixed for v0.5.1. The fix keeps the design of
`REPORT-CARRIERS.patch` and departs from it in two places, which
`NOTES-THREADS.md` §5, Fault 6, gives the reasons for.
