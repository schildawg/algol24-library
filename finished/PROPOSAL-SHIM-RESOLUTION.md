# Proposal: a foreign library beside the program should outrank the installed one

**From:** the `algol24-library` project, as a user of the language

**Status:** **FINISHED — DECLINED, for a reason this document did not reach,
and it contained two false statements.** The library-side fix is built, so
there is no outstanding work on either side of it.

⚠️ **The decline rests on a recorded decision this document never found, and
that decision is committed.** `finished/PROPOSAL-LIBRARY-PATH.md` in the
compiler project holds it: the language **cannot read an environment
variable** — there is no `GetEnv` built-in — so one honoured by the runtime for
shared objects would be unreachable from the module loader in
`compiler/Parser.a24`, and one spelling meaning two different things for the
two kinds of file is the trap rather than the convenience. That document
dropped `ALGOL24_PATH` on exactly this ground and kept `ALGOL24_LIB` only
because `graph` reads its glyph file itself rather than through a processor.
This document's argument — that a variable nobody sets changes which file no
program opens — is correct and answers a different objection than the one on
record.

⚠️ **The reply this Status block used to cite is GONE, and the claim it
carried is withdrawn.** It read: *"The core replied the same day with
`PROPOSAL-SHADOWED-LIBRARY.md`, which … proposes this document's own open
question 2 instead."* Checked 2026-12-11, that file is **not in the compiler
repository, tracked or untracked** — it was never committed. So the stderr
diagnostic is **not on record as adopted**; it remains open question 2 below,
unanswered. ⚠️ **A reply read from a working tree is not a decision**, and
citing one as though it were is how this document came to assert something
that no longer exists.

⚠️ **The same recorded decision explains why `test.sh`'s copy is the
sanctioned route rather than a trick.** `PROPOSAL-LIBRARY-PATH.md` says
exec'ing from `libexec` stays *"because that is what keeps `argv[0]` where the
search starts from"* — so where the processor is run from is the intended
control over [FUN-017]'s first place, and running it from a copy beside the
local shims uses the mechanism as designed.

⚠️ **Two statements here are false, verified on 0.5.7:**

- *"It is already the half-answer. `ALGOL24_LIB` reaches `.a24` units."* It
  does not. A unit placed only in `$ALGOL24_LIB` is not found, with or without
  the variable set, and the failure does not list it among the places tried.
  `ALGOL24_LIB` is the **library's own** variable, declared in `graph.a24` and
  read through `dos.GetEnv` for a glyph file. ⚠️ **`CLAUDE.md` already said
  this correctly**, so this document contradicted its own project's
  documentation.
- *"So there is no library-side fix."* There is, and it is the first place in
  the order this document quotes: [FUN-017] searches **beside the running
  binary** first. Running the processor from a copy placed beside the local
  shims reaches them. `test.sh` does that now, with a build stamp to keep it
  honest — `DEFECTS.md` H-5 has the measurements, and its library half is
  closed.

**What survives is the half the core adopted**: the magnitude for the
compiler's own library, and that a packaging change rather than a code change
turned a sound gate decorative in silence. Both are quoted in the reply. The
ask follows unedited.

**Concerns:** one opt-in redirect for the file an `external … in 'lib….so'`
clause names. No reordering, no new syntax, and no change to what any existing
program resolves.

---

## Summary

`./test.sh` builds this library's eight shims and then tests the **installed**
ones instead. Measured on 0.5.7 — `libmathffi.so` rebuilt locally with
`alg_libmath_round` returning `999999`:

```console
$ ./build.sh && algc --test math.a24
All 78 tests passed.

$ algvm --test math.a24
All 78 tests passed.
```

`Round` was wrong by five orders of magnitude and 78 tests covering it passed
on both processors, because neither reached the file `build.sh` had just
written.

⚠️ **This is a silently green gate, which is the worst failure shape there
is.** The suite does not warn, skip or slow down; it reports success about code
it did not execute.

**What is asked for:** that **`ALGOL24_LIB`**, or some variable, be searched
for a bare library name **ahead of the installed library** — so a project
building its own shims can point the search at them. Nothing changes for a
program that sets nothing.

---

## This is specified, and the specification named the consequence

⚠️ **[FUN-017] is explicit and should be quoted before anything is asked of
it.** A library name is searched "beside the **running binary** first, then in
an **installed library** if there is one, then in the **working directory**,
and only then wherever the operating system itself looks." And:

> ⚠️ **The working directory is last of ours rather than second**, which is
> where [MOD-002] puts it for a unit. A shim found there is the one case the two
> searches order differently, and the reason is that this rule arrived a release
> after the other: placing it second would change which file an existing
> program opens, where placing it last can only turn a failure into a success.
> A unit taken from the working directory may therefore pair with a shim taken
> from an install — which needs a name duplicated in both places to happen at
> all.

So the pairing this document is about is **stated in the rule**, the ordering
is deliberate, and the reason for it is a good one: last place can only turn a
failure into a success, where second place would change a working program.

⚠️ **This library has therefore recorded it as a HAZARD and not a defect** —
`DEFECTS.md` H-5 — because the language behaves as specified and the sharpness
is the library's to defend against. What follows is not a complaint that the
rule is wrong.

**What the rule did not price is the magnitude for its own library.** "A name
duplicated in both places" reads like a corner; for this repository it is every
shim on every run, because the thing being developed is also the thing
installed. One sentence of specification covers a project whose entire C gate
reports success about code it has not run.

---

## Why it happens

Two things are each reasonable and together are not.

**A `.a24` unit resolves the working directory first.** That is what lets this
repository test the units it is editing rather than the installed ones, and it
is right.

**A `.so` resolves the install directory first.** Both formulae now ship a
snapshot of this library's compiled shims:

| formula, 0.5.7 | `lib*ffi.so` shipped |
| --- | --- |
| `algol24` | **8** |
| `algol24-vm` | **8** |

So the compiler loads **new Algol-24 source against old C**. Neither half is
wrong alone; the pairing is, and the pairing is what every run gets.

⚠️ **The two halves of one library disagreeing about which copy is current is
the whole fault.** A unit and its shim are written together, versioned
together and shipped together. There is no case in which a program wants one
from here and the other from there.

### What changed was the duplication, not the rule

[FUN-017] needs "a name duplicated in both places" before anything happens.
Until recently that precondition was absent under `algc`: the `algol24` formula
shipped **no** shared objects — measured 2026-11-12 at 0.3.2, where
`ls .../algol24/0.3.2/libexec/lib/*.so` matched nothing. The working directory
was the only place a shim could come from, so it was always the right one.

When `algol24` began bundling them, the precondition arrived and the specified
consequence followed. ⚠️ **No line of code changed anywhere, in the compiler or
here, to bring it about** — a package gained eight files and a gate that had
been sound became decorative. That is the part worth reporting even though the
rule anticipated the mechanism: the trigger is a packaging decision, and
nothing in the toolchain says when it has been pulled.

## What was tried, and does not work

Against a working-directory `libmathffi.so` holding a symbol the bundle does
not have, on 0.5.7:

| | |
| --- | --- |
| `DYLD_LIBRARY_PATH="$PWD"` | `No foreign symbol 'alg_libmath_probe' in 'libmathffi.so'.` |
| `DYLD_FALLBACK_LIBRARY_PATH="$PWD"` | the same |
| `ALGOL24_LIB="$PWD"` | the same |
| an **absolute path** in the `in` clause | **resolves** — answers `777` |

⚠️ **So there is no library-side fix.** The absolute path works and cannot be
used: an `in` clause takes a **string literal** [FUN-014] and cannot ask what
host or directory it is on, which is the same wall that made `.so` the
extension on every platform and made `graph` stop naming SDL's own file. A
per-platform rewrite of every declaration is what this library already
refused once, for good reasons that have not changed.

`ALGOL24_LIB` is the near miss: it exists, this library already asks for it,
and `graph` reads a glyph file through it — but it does not reach `.so`
resolution.

---

## What is asked for

⚠️ **Not a reordering.** Putting the working directory second is what
[FUN-017]'s own reasoning refuses, and the refusal is right: it would change
which file an existing program opens. This document does not ask for it.

**The ask is an opt-in redirect: let `ALGOL24_LIB` be searched for a bare
library name, ahead of the installed library.**

⚠️ **It satisfies [FUN-017]'s stated objection exactly.** The rule's reason for
last place is that second place "would change which file an existing program
opens". A variable nobody sets changes which file **no** program opens. Every
existing program resolves precisely what it resolves today; only a caller that
asks gets anything different. The property the rule was protecting is kept
whole.

Three further reasons it is the cheap answer:

- **The variable already exists and already means this.** `ALGOL24_LIB` is
  where this library's files are; `graph` already reads its glyph file through
  it, and `./test.sh` already exports it as `$PWD`. No new concept.
- **It is already the half-answer.** `ALGOL24_LIB` reaches `.a24` units.
  Extending it to the shims makes one variable deliver a whole library, which
  is [FUN-017]'s own closing argument — *"the same directories as the units',
  because a library is one install"* — applied to the one place the two
  searches part company.
- **It is testable from outside.** A fixture can set it and assert which copy
  answered, which nothing can do today.

**A weaker form would do.** A variable read only under `--test` would be enough
for this repository to tell the truth about its own C, and would touch no
ordinary run at all.

## Risks

**A search-path variable is a search path, and those have a security shape.**
Anything that redirects where code is loaded from can be set by something other
than the person who wrote the program. It is weaker here than the general case
— the clause names a specific file rather than a directory to scan, and
`ALGOL24_LIB` already redirects `.a24` units, which is code too, so the
boundary has been crossed already by a wider door. But "already true of the
units" is an argument for consistency, not for safety, and the core may
reasonably want the shim variable to be separate, or read only under `--test`.

**It adds a second way to answer one question.** A bare name would then
resolve from four places plus the operating system, and a failure message
wanting to name "no place was tried" gets longer. [FUN-017] already keeps that
message honest for a path-bearing name; a variable adds a case to it.

**It does not fix the silence.** Even with the redirect, a project that forgets
to set it gets the installed copy and no indication. See the open question
below about whether a duplicated name is worth a word on stderr.

## Open questions

1. **Is `ALGOL24_LIB` the right variable**, or does the shim search want its
   own? It already means two things — where units are, and where `graph`'s
   glyph file is. A third meaning is cheap for a caller and one more thing for
   the rule to say.
2. **Should a duplicated name say something?** The cause of this report is not
   the ordering but the silence: a unit from the working directory pairing with
   a shim from an install is, by [FUN-017]'s own account, worth knowing about.
   A word on **stderr** when a bare name resolves to an install while a file of
   that name sits in the working directory would have made this visible the
   first time rather than on a deliberate probe. That may be the better ask
   than the redirect, and the two are independent.
3. **Does the compiled back end want the same?** A compiled binary `dlopen`s by
   bare name at run time [FUN-014], so it asks the same question.

## What this library will do until it is fixed

⚠️ **Make the gate fail loudly instead of passing blindly.** `build.sh` can
stamp a known symbol into a shim and `test.sh` can assert the resolved library
carries it, so a stale resolution is an explicit error. That is a guard against
a wrong answer, not a fix: the tests would still run against the installed C,
they would merely stop claiming otherwise.

The alternative on offer was to point the suite at a source-built `algvm`.
This library declined it: it would make the standard test command depend on a
compiler build tree, which is outside this repository's remit — and it is not a
fix either way, since `algc` now resolves the same installed shims.

---

## Appendix: how the evidence was gathered

Everything came from running `algc` and `algvm` **0.5.7** on macOS/arm64, and
from `ls` and `nm` against the two Cellar directories.

The probes: `libmathffi.so` rebuilt from this repository's own `mathffi.c` with
`alg_libmath_round` returning a constant, `math`'s suite then run under both
processors, and the source restored afterwards; a throwaway `libmathffi.so`
holding `alg_libmath_probe`, a symbol neither bundle has, placed in a working
directory and reached by a bare name, by three environment variables and by an
absolute path; `nm -gU` over both bundles' `libmathffi.so` to confirm they
carry the library's current symbols; and `ls .../libexec/lib/*.so | wc -l`
against both formulae.

⚠️ **No compiler source was read.** This library's rules forbid reading the
implementation to work out how something behaves. The search order above is
what the behavior shows, not what any code says, and the core may find the
cause is not where this document guesses.
