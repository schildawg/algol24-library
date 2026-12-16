# Defects and hazards found while building the library

Problems found by using Algol-24. Nothing here is fixed in this repository.

Three kinds of thing, and the distinction matters:

| | What it is | What to do |
| --- | --- | --- |
| **Defect** | the language behaves *wrongly* | record here, tell the user, who fixes it in the compiler project |
| **Gap** | the language does not offer it | answer with an `external`, no ceremony, not recorded here |
| **Hazard** | the language behaves *as specified*, and the specified behavior is sharp | record here so the library defends against it; not the compiler's to fix |

---

## Defects

### L-17 — the machine crashes when a body with more than 256 constants runs beside carriers

**Status:** open, on the tapped 0.8.5. Found by `prism` on 2026-12-15 and
reported to the core as defect 1 of its `REPORT-CARRIERS.md`, with a patch.
Reproduced here: three runs of three.

A program with 300 globals, read by a body that eight jobs `Offload`:

| | |
| --- | --- |
| `algvm` | `Index -222 out of range 0..255.`, then twice `No handler for opcode 225.` |
| compiled with `-DALG_CARRIERS` | correct, three runs of three |
| `algc` | not exposed: `Offload` runs every body on the caller |

The cause is the core's account and not checked here: a machine variable,
`Wide`, that every carrier shares. The trigger is more than 256 **constants in
one body**, not globals as this entry first said; the program above qualifies
because its main script is that large and runs beside the carriers.

**Fixed in staged `v0.8.6-dev.1`**, commit `62f59bc`, and verified here: three
runs of three. Open until a release carries it.

**What it costs this library.** `Offload` on the machine is safe only in a small
program, and nothing in `threads.a24` can defend against it. Every carrier test
here is small, so a green suite says nothing about it.

The same report gives the core four more: a lock on every String literal that
makes four carriers slower than two, a static buffer in overload selection, a
`carrier var` that is not a collector root without `-DALG_CARRIERS`, and a raise
lost when a raised value's own `ToString` raises. None has been reproduced here.

The core found a sixth while fixing those, and this one is reproduced here: on
0.8.5's machine, where a carrier makes a program's first coroutine, every later
`Close` on main skips its `finally` blocks and reports success. `threads` makes
its coroutines on main and is not exposed. Fixed in `v0.8.6-dev.1`: one cleanup
of one, against none.

### L-18 — a stack overflow on a carrier kills a compiled program without a word

**Status:** open on 0.8.5. Reported to the core 2026-12-16 and **fixed the same
day in staged `v0.8.6-dev.2`**, commit `b4863c5`, verified here: the overflow is
reported, earlier output is kept and the exit is 70, as on main. It still ends
the program. Open until a release carries it. The cause is the core's account:
the signal stack the handler needs is kept per thread, and only main had one.

| compiled with `-DALG_CARRIERS` on 0.8.5, unbounded recursion | |
| --- | --- |
| on main | `Uncaught: The call stack overflowed.`, exit 70, earlier output kept |
| in an offloaded body | no output at all, exit 132 |

On the machine the program survives. The `Job` never finished there, which was
this library's fault and is fixed in v0.5.2: `NOTES-THREADS.md` §5, Fault 7.

## Closed` was found by this library using the language, and every closure was
verified here against a release a user can install rather than against the
core's working tree or a staged build.

## Closed

### L-7 — a declared return type launders an untyped value past the check that refuses it

**Status:** ⚠️ **CLOSED in 0.8.4, as a WARNING rather than a refusal, by the
user's decision on 2026-12-15** — and closed is not the same as impossible, which
is the sentence to read before the rest.

[ERR-010] now warns at every site where an untyped expression meets a written
type it is not checked against: a declared return and a field write, the two
contexts that adopted what the other two refuse. Verified on the tapped 0.8.4 and
0.8.5 — the warning named all **55** of this library's sites. ⚠️ **What remains is
the behaviour this entry describes, now specified and no longer silent**: a
program that ignores the warning can still carry an untyped value past a written
type. By this file's own taxonomy that is a **hazard** — the language behaving as
specified, sharply — and this library defends against it the way it defends
against the others: every one of its 55 sites carries `as T`, which restores the
check, and the suite going green after the casts is the measurement that none of
them was laundering a wrong type.

The core chose a warning over a refusal on a measurement, not a preference: a
strict version over three projects broke **88** sites, every one an untyped
expression and not one a wrong type, so refusing would have broken this library
and `prism` to catch nothing.

Opened 2026-12-12 on 0.6.0; re-scoped once when this entry's first wording —
*"enforced by nothing"* — was shown to be wrong. Re-measured and **RE-SCOPED
2026-12-12 on 0.6.0**, all three processors.

⚠️ **IT IS TWO CONTEXTS AND THIS ENTRY ONLY EVER HAD ONE.** A **field** launders
identically: `H.Count := Untyped ('s')` is taken where
`var N : Integer := Untyped ('s')` is refused, so two of [VAL-001]'s four written
assignment contexts adopt what the other two refuse. The core found that by
writing this entry's own reproduction out in all four, which is a thing this
entry could have done and did not.

⚠️ **AND IT WARNS RATHER THAN REFUSING BECAUSE OF A MEASUREMENT OVER THIS
LIBRARY.** The core built the strict version first and ran it across three
projects: **88 sites, of which 55 are this library's** — `graph` 19, `crt` 13,
`threads` 10, `file` 7, `reflect` 3, `strings` 2, `sound` 1. Every one of the 88
is an *untyped expression* rather than a wrong type, a known mismatch having
always been refused, so refusing would have broken this library and `prism` to
catch nothing. That version was thrown away.

**So expect 55 warning lines on the next build**, [ERR-010]'s newest, on stderr
and non-blocking. ⚠️ **Most of them are `Exit this.W * 2`** — a field read
through `this` is untyped to the checker, so a method returning an expression
over its own fields warns, and that is the written type genuinely not being
checked rather than anything wrong with the code. ⚠️ **The remedy costs no
floor, which is measured here rather than assumed**: `Exit X as Integer`
compiles and answers correctly on **0.8.3**, so adding the casts would not move
any row of the floor table. Whether to add 55 of them or carry the lines is
open.

⚠️ **THIS ENTRY USED TO SAY "A DECLARED RETURN TYPE IS ENFORCED BY NOTHING"
AND THAT WAS WRONG.** The core corrected it and the correction was verified
here: the return-type check **exists and raises**, and it reads **inferred**
types and follows them through a local.

| what was written | 0.6.0 |
| --- | --- |
| `function F () : Integer;` returning `'text'` | **refused**, `Expected Integer, found String.` |
| `const Label := 'text';` returned from a `: Integer` function | **refused**, same message |
| the same through `var Held := Label;` first | **refused**, same message |
| `const Transparent := -1;` returned from a `: Integer` function | accepted, correctly |

So a *known* mismatch is refused today, which is most of what the old wording
denied. What remains is narrower and sharper.

**The defect is the UNTYPED path, and it is a laundering rather than a gap.**
The same value, by two routes:

```console
$ algc direct.a24           # straight into the typed variable
[ERROR] direct.a24: Expected Integer, found an untyped expression.
      5 |     var N : Integer := Untyped ('a string');

$ algc laundered.a24        # through a function that DECLARES : Integer
a string
false
```

`Untyped` takes an unannotated parameter and returns it, so its result has no
type. Assigned straight to `var N : Integer` that is **refused**. Routed
through `function Lie () : Integer; begin Exit Untyped ('a string'); end` it is
**accepted**, and `N` then holds a String while `N is Integer` answers
`false`. ⚠️ **Compiled gives the same two lines**, so this is not an
interpreter-only slip.

⚠️ **AND THE SPECIFICATION IS ON THE REFUSING SIDE, which is what makes this
a defect rather than a sharp edge.** Read at `5698b19`:

- **[VAL-001]**: *"A value **of** type `Any` is not assignable to a written
  type; only the reverse holds."* It names no exception for a return.
- **[VAR-006]**: *"A value whose type is `Any`, **or whose type could not be
  determined at all**, does not satisfy a written type."* And: *"**A type is
  not a suggestion once it is written.** Where a program declares a type, every
  value reaching that variable either has the type already or is converted by
  an expression that says so and checks it. This is what lets a declared type
  be relied upon — by a reader, and by the C back end, which can only generate
  a machine representation for a variable whose type it may trust."*
- **[VAR-003]**: a declared type constrains the initializer and every later
  assignment.

The direct case obeys all three. The laundered case defeats [VAR-003] by
satisfying it with a promise that [VAL-001] says cannot be made, and the
compiled run is the case [VAR-006]'s last clause is explicitly about.

⚠️ **AND THE ARGUMENT DOES NOT NEED [VAL-001] READ GENEROUSLY, which is the
stronger form and is the core's.** This entry first argued from [VAL-001]'s
silence about returns — an inference about the rule's scope. It is not needed,
because **a declared return type is already one of [VAL-001]'s contexts and the
language proves it by converting there.** Measured here on 0.6.0, both
processors:

```algol24
function AsDouble () : Double;
begin Exit 1; end
```

answers **`1.0`**, with `is Double` true and `is Integer` false. The Integer is
**widened at the return boundary** exactly as `var D : Double := 1;` widens it,
and widening is a clause *of* [VAL-001] via [VAR-004] rather than a separate
rule that happens to apply. ⚠️ **The specification says so in its own
conformance case**, read at `5698b19`:
`conformance/0140-widening-at-every-context.a24` carries the line
`// A parameter and a declared return type.` above
`function F (X : Double) : Double; begin Exit X; end`, among a declaration, a
const, an assignment, a field and a parameter.

**So this is an inconsistency INSIDE one context rather than a question about
which contexts [VAL-001] covers.** The same boundary applies [VAL-001]'s
widening clause and ignores its assignability clause: it converts an Integer to
a Double because the rule governs it, and accepts a value the same rule says
cannot satisfy a written type. That is a narrower and harder claim than the
first one, and it is the core's — found by it after this library said where to
look, verified here against the specification and both processors.

⚠️ **THE FIX IS NOT "REFUSE UNTYPED VALUES", AND THE CORE IS RIGHT TO REFUSE
THAT.** It cites [VAR-006]'s own note that refusing an untyped value at an
assignment *"refused correct code, and the wrong trade would have been to
punish a program for the checker's blind spot"* — and it reverted a day's work
for that rule earlier this week. That note is about a value whose type really
is right and which the checker cannot see. **This is the other thing:** a value
that acquires a *written* type it does not have, and is then relied on
downstream. The narrow form is that a subprogram's declared return type should
constrain its own `Exit` exactly as [VAR-003] constrains an assignment — which
is what the direct case already does one line away.

⚠️ **AND 0 HERE IS NECESSARY WITHOUT BEING SUFFICIENT.** The number that
decides whether a fix is a refusal or a warning is what the **compiler's own
sources** trip on, which is the method [VAR-006]'s note records for its three
blind spots — *"found by tightening the check and seeing what the compiler's
own sources tripped on"* — and that measurement needs the tightened check and
was the core's to take. This library is the smaller and newer program of the
two, so its zero bounds the blast radius rather than settling it.

⚠️ **TAKEN, AND IT SETTLES THE SHAPE OF THE FIX: 114.** The core implemented
the tightening and then measured it: it **refuses 114 sites in the compiler's
own sources and leaves the compiler unable to compile itself.** So the two
numbers are **0 here and 114 there**, and together they say a **refusal is
wrong and a warning is right** — not because refusing is the wrong idea but
because 114 correct programs' worth of existing code would stop compiling,
which is exactly the trade [VAR-006]'s note was written about. That is the
core's measurement of its own sources, reported 2026-12-12 and not verified
here; nothing in this library can reach it.

⚠️ **And the order it was done in is the lesson, by its own account.** The
tightening was implemented *before* the 114 was measured — ten minutes of
counting would have saved the attempt. **Measure the blast radius before
building the fix**, which is the same rule as this file's own red-before-green
one pointed at a change rather than at a check.

**What this library will do:** nothing. It writes no such function; the count
below is 0. Recorded because a consumer can be bitten, and because
`var N : Integer` holding a String is the kind of thing that is discovered far
from where it was caused.

### The count this library owed, and who measured it

⚠️ **AND SINCE 2026-12-15 THE ZERO IS MEASURED ON THE UNTYPED PATH TOO, WHICH
IS THE PATH THE PARAGRAPHS BELOW COULD NOT REACH.** What follows was true and
incomplete: the return-type check runs on every compile and refuses a *known*
mismatch, so a green suite proved no known mismatch existed. It proved nothing
about the **untyped** sites, which is the whole of this defect — the check does
not look at them. The core's 0.8.4 warning named them: **55 sites**, `graph`
19, `crt` 13, `threads` 10, `file` 7, `reflect` 3, `strings` 2, `sound` 1.

Every one now carries `as T`, which restores the check where the declaration
wanted it — a wrong value at a cast **raises** rather than flowing on. So the
suite going green after the casts is the measurement the paragraphs below
assumed: **none of the 55 was laundering a wrong type.** Both processors, every
unit, 130 reference examples 0 wrong, and zero warnings left in the library.

⚠️ **The cast costs no floor, and that was measured by the core rather than
read off the specification.** They built v0.1.6 and v0.1.0 from their tags and
ran the cast in a return, a declaration and a field write, interpreted and
compiled: correct in all twelve cells. `as` has been in the language since
v0.1.0, so `strings`, `sound` and `crt` stay at 0.1.6.

⚠️ **AND THE CASTS CAUGHT A MISTAKE OF THEIR OWN ON THE FIRST RUN, WHICH IS
THE ARGUMENT FOR THEM.** Thirty-two were applied programmatically from the
warning's own text, which names the expected type, and all thirty-two were
right. Fifteen sat in shapes the script could not parse and were typed by hand
— and **two of those fifteen were wrong**: `FillRowsOf` cast to `Integer` where
it answers `List`, `GetPalette` to `List` where it answers `Map`. The suite
answered `Expected List, found Integer.` at first use, `graph` failed to load,
and 57 reference examples went red with it. **A wrong cast fails loudly; a
missing one is silent** — which is the trade the casts exist to make, shown on
the library's own author. The read types were never wrong; the remembered ones
were wrong at the rate a guess is.


⚠️ **The answer is 0, and the proof is better than the scan that first
produced it.** This repository's own suite is the measurement: the return-type
check runs on **every compile**, so it has already run over all thirteen units
many times, and a mismatch among them would have failed a test run. **Thirteen
units green is the number**, measured by the real checker over the real code.
That is the core's argument and it is better than mine.

The scan is kept for its inventory of shapes rather than its total: **244**
subprograms declare a return type, **519** `Exit`s sit inside them, **0**
return an untyped call, an `Any` parameter or a local assigned from one, and
**31** return a name typed by its initialiser — `const Transparent := -1;`,
`const KeyClose := #57384;`, `var ScreenCols := 0;`, `var Emitting := False;`
among them. ⚠️ **The 0-or-31 fork this library reported DOES NOT EXIST**: the
checker reads inferred types, so those 31 are checked and correct, and would
raise if they were wrong.

⚠️ **One limit of that scan is worth keeping beyond this entry**, because the
next textual scan over `graph.a24` will meet it: a **bodyless `external`
declaration preceding a subprogram** makes a naive body-extractor attribute the
following lines to the wrong routine. It reported `graph.a24:1660` against
`SDL_Init` when the line is inside `ButtonBit (Which : Integer) : Integer`. The
counts were right; the enclosing-subprogram names were not.

### L-16 — `alg_carrier_call` touches the handoff table without its lock

**Status:** ⚠️ **CLOSED in 0.8.5, verified here on the tapped build.** The
same four sanitizer runs report **0 races**, where the handoff table read 7 on
0.8.4 and 5 on staged dev.2. Verified first against staged `v0.8.5-dev.3` at
commit `334dd13` and again against what the tap installs, which is the
difference the scheme exists for.

**Status:** open until a release carries it. **Fixed in staged
`v0.8.5-dev.3`, commit `334dd13`, and verified here** by the instrument that
found it. Found 2026-12-15 on the tapped **0.8.4** under ThreadSanitizer.

| `carriers.sh` with `TSAN=1`, carriers on | races |
| --- | --- |
| tapped 0.8.4 — **the red control** | **10**, and the script fails |
| staged dev.3, four runs | **0**, **0**, **0**, **0** |
| tapped 0.8.4, carriers **off** — the other control | **0** |

⚠️ **The script's zero means something only because its ten does.** It is new
today, and a race gate that has never reported a race is a green that cannot
fail; run against a release known to race it reports ten and refuses, so its
silence on dev.3 is a reading. The carriers-off row is the second control: the
same build without the switch reports nothing, which is what puts every one of
the ten on the carriers. Four runs rather than one because a sanitizer reports
only interleavings that happened.

The full series across the three builds, by which reports went away rather than
by how many:

| races naming | 0.8.4 | dev.2 | dev.3 |
| --- | --- | --- | --- |
| the generated statics, **L-15** | 4 | **0** | 0 |
| the handoff table, **L-16** | 7 | 5 | **0** |

The core's repair copies the work out under the lock and leaves the slot live,
because the machine's entry asks for the work by the same handle, then releases
it after; the lock is a leaf, taken while holding no other. Their measurement:
six races before, none after, over 566,105 handoffs.

Seven of the eleven races in this library's first sanitizer run named
`alg_handoff` against `alg_carrier_call`. ⚠️ **The asymmetry is the readable
part**: the main thread's side reports `(mutexes: write M0)` and the carrier's
side reports none.

The core confirmed it from their source rather than from this report, and
corrected a claim of theirs in doing so — they had said the carrier paths were
TSan-clean at 0.8.4, where what they had exercised was enter, leave, the churn
and collection, **not the handoff path**. `alg_carrier_call` reads the live flag,
reads the work and clears the flag at four sites with no `handoff_enter()`,
where `alg_handoff` and `handoff_forget` both take it.

⚠️ **Why it is not fixed yet, which is worth recording because the obvious
repair is wrong.** Claiming the slot under the lock and releasing before running
the work is the shape that suggests itself, and their own note records that
freeing it first made the machine's entry answer
`That handle names no handed-off work` — because that entry asks for the work by
the same handle. So the claim and the lifetime have to be untangled rather than a
lock dropped around the existing shape. `v0.8.5-dev.2`'s MANIFEST says so under
*what is not fixed here*.

**This library is not blocked on it.** `Offload` parks a handle on the calling
execution and the pool's workers call it; nothing here holds a handle across
anything, and the race is between the park and the call rather than inside
either.

### L-15 — the C back end holds short-circuit operands in file-scope statics, which two carriers race

**Status:** ⚠️ **CLOSED in 0.8.5, verified here on the tapped build.** Four
runs of `TSAN=1 ./carriers.sh` report **0 races** with both compiled
configurations at 58 of 58, where the same gate reports races on 0.8.4 — so the
zero is a reading. The series across the builds, by which reports went away:
generated statics 4 on 0.8.4, 0 on staged dev.2, **0 on the tapped 0.8.5**.

**Status:** ⚠️ **CONFIRMED BY THE CORE FROM THEIR OWN SOURCE AND FIXED IN A
STAGED BUILD** — `v0.8.5-dev.2`, commit `2b69205`, verified here. Open until a
release carries it. Found 2026-12-15 on the tapped **0.8.4**, compiled with
`-DALG_CARRIERS`, under ThreadSanitizer.

⚠️ **IT IS A WRONG ANSWER AND NOT MERELY A REPORTABLE RACE, WHICH IS THE CORE'S
MEASUREMENT RATHER THAN THIS FILE'S.** They drove the real emitted expression
from two carriers rather than trusting the warning, and
`100 < 10 and 1 < 10` answered **true**:

| rounds | times the short-circuiting side answered `true` |
| --- | --- |
| 80,243,902 | **226** |
| 79,569,155 | **108** |
| 79,444,459 | **94** |

Only the short-circuiting side can be wrong, being the only path that reads the
slot for its answer. The emitter's own doc said *"each occurrence gets its own
slot, so nesting cannot make two share one"* — true about nesting and silent
about threads, which is this file's recurring shape: a comment correct when
written and never re-read against what changed.

⚠️ **AND THE FIRST FIX COST 60%, WHICH IS WHY THE SHAPE OF ONE MATTERS.** One
thread-local per occurrence took their self-compile from 4.47–4.56 s to
**7.08–7.10**, because a thread-local costs a descriptor lookup and a function
with six short-circuits paid six. What shipped is one per-carrier **array** per
file — one lookup the C compiler hoists — measured 4.40–4.61, the band before
the fix. The eleven `or_0`–`or_10` below are now `or_slots[11]`.

**Verified here against the staged build**, by the same instrument that found
it, which is the discrimination rather than a bare green:

| ThreadSanitizer races naming | tapped 0.8.4 | staged dev.2 |
| --- | --- | --- |
| `m_cellclaimer_run_0` / `m_literaljob_run_0` — the generated statics | **4** | **0** |
| `alg_handoff` / `alg_carrier_call` — the handoff table, **L-16** | 7 | 5 |
| total | 11 | 5 |

and the emitted C now declares `static ALG_PER_CARRIER Value or_slots[11];` with
**zero** of the old per-occurrence statics. ⚠️ **Read from the EMITTED C, which is
an artifact in this repository's own build directory rather than the compiler's
sources** — so the mechanism below is measured here and is not an inference
about the runtime's insides.

`and` and `or` yield an operand [EXP-010], and the back end materialises that
operand into a **file-scope static**. One emitted file carries eleven of them:

```console
$ grep -nE '^static Value [a-z]+_[0-9]+;' threads.c
100:static Value or_0;
104:static Value or_1;
...
220:static Value or_10;
total: 11
```

So every `and` or `or` in a program writes a global, and two carriers evaluating
one at the same time write the same global.

**Measured, with both stacks naming two pool carriers:**

```console
WARNING: ThreadSanitizer: data race
  Write of size 8 at 0x0001027120c8 by thread T31:
    #0 m_cellclaimer_run_0 threads.c:5696
    ...
    #7 alg_carrier_call algol.c:9123
    #8 alg_pool_trampoline threadsffi.c:666
  Previous write of size 8 at 0x0001027120c8 by thread T29:
    #0 m_cellclaimer_run_0 threads.c:5696
    ... identical
  Location is global 'or_6.0'
```

⚠️ **`Location is global` is the whole finding.** The source at that line is
`while CellRead (this.Gate) < this.Expect and Waits < 1000 do`, whose operands
are a field of `this` and a local — nothing shared. The shared thing is the
compiler's temporary, and this library declares no global of that name.

**Eleven races in the run, of which four name this shape** and seven name
`alg_handoff` against `alg_carrier_call` on the handoff table, where the main
thread's side reports `(mutexes: write M0)` and the carrier's side does not —
that second group is the runtime's and is reported as data rather than
diagnosed here.

⚠️ **AND ALL 58 TESTS PASSED IN THE SAME RUN.** The race is silent: the
sanitizer is the only thing that saw it, which is why it survived twenty clean
repetitions on the machine and four configurations of the suite. A green is not
evidence of the absence of a race, and this is the sharpest instance of that
rule this repository has met.

**Why it is larger than its own measurement.** `and` and `or` are ordinary
operators. Any guest code reaching a carrier may use one, so this is not
specific to a test fixture; it is specific to **compiled code running on more
than one carrier**, which is exactly what level 3 exists for. `threads.a24`
alone emits eleven of these statics.

### L-14 — `alg_carrier_leave` does not give the slot back, so a program may register about 64 carriers ever

**Status:** ⚠️ **CLOSED in 0.8.4, verified here on the tapped 0.8.5** by this
entry's own instruments, which is the rule this file holds a schedule-sensitive
defect to. The slot instrument answers **0 every round** for twelve rounds of ten
carriers, where 0.8.3 climbed 11, 22, 33, 44, 55 and then refused; and the
20-round program that read **192 wrong of 320** and faulted once in three reads
**0 wrong** in three runs. The fault it hid — a collection racing a registering
carrier — is the same report, and is closed with it.

**Status:** open here. **Fixed in the core and tagged v0.8.4 on 2026-12-15**,
which is not in the tap yet — so nothing about the fix is verified against an
installed keg and this entry stays open until it is. Found on 0.8.3, measured on
the bytecode machine and reproducible in twelve lines.

⚠️ **THE CAUSE, WHICH IS THE CORE'S ACCOUNT OF THEIR OWN SOURCE.** The roster
**counted registrations where it should have counted occupancy**:
`alg_carrier_enter` took the next index unconditionally and never looked for a
slot a carrier had given back, so leaving nulled the record and the slot stayed
spent. They reproduce this entry's instrument byte for byte — 11, 22, 33, 44,
55, then -1 — and report 120 registrations ten at a time now reaching a highest
slot of **3**, and 5,000 reaching **6** with none refused. The cap remains a cap
and still means what it meant: 80 carriers asking at once get 63 slots and 17
refusals, and the roster recovers to slot 1 once they leave.

⚠️ **AND THE FACT WAS WRITTEN DOWN TWICE IN THEIR OWN FILE** — that
`carriers_known` is a high-water mark and not a count, and that `enter` and
`leave` are its only writers so nothing else puts it back. Both true, both
written about a different question, and neither ever read as the question this
entry asked. The same shape as the render scratch's comment under L-13: true
when written, and never re-read against the thing that changed.

⚠️ **THE FAULT THIS ENTRY RECORDED AS UNEXPLAINED IS THE SAME REPORT, AND THE
LEAK WAS HIDING IT.** A collection asked whether anyone else was registered and
skipped the stop when the answer was one — but that question cannot be answered
at that moment, because a carrier can arrive during the answer. One registering
while the sweep was already walking the registry had no stop to park on, ran
beside the collector, and a brand-new object is born unmarked, so the sweep
freed it under the carrier holding it. ⚠️ **Their probe for it exited 0 against
0.8.3 because the leak starved the race**: once the roster was spent the program
stopped making carriers and spent the rest of the run doing nothing. That is why
it showed here **once in three** rather than always, and it means **fixing L-14
alone would have made this worse rather than better.** Recording it separately
was right, and reporting it as unexplained rather than folding it into the count
is what kept it visible.

⚠️ **TWO MORE CAME OUT OF LOOKING RATHER THAN OUT OF ANY REPORT**, one of them
introduced by the fix itself: a registry segment recorded the **slot** allowed to
append to it, which named one thread for a whole run only while slots were never
reused — reused, two threads write one count and an object is registered twice
and released twice, seen as a 60-element List answering
`Index 59 out of range 0..0`. And every stop asked for one parker too few
wherever the collector is not itself on the roster. ⚠️ **The lesson this library
should take is the second one's shape**: a fix for a leak made a latent
assumption live, which is exactly what 0.8.3's `-2` did to this library's own
hand-written widths.

A carrier slot is allocated monotonically and never reused. Registering and
leaving in matched pairs still exhausts the roster, after which
`alg_carrier_enter` answers **-1** for the rest of the process.

Twelve rounds, each starting ten pool carriers, running one piece of work and
stopping them — every worker joined and every one called `alg_carrier_leave`,
which is what `stopped 10` reports:

```console
here at start   0
  round 1  started 10  stopped 10  here now 11
  round 2  started 10  stopped 10  here now 22
  round 3  started 10  stopped 10  here now 33
  round 4  started 10  stopped 10  here now 44
  round 5  started 10  stopped 10  here now 55
  round 6  started 10  stopped 10  here now -1
  ...
  round 12 started 10  stopped 10  here now -1
```

⚠️ **The climb is the finding, not the refusal.** `here now` is the slot
`alg_carrier_enter` answered for a thread that registered and left again
immediately, so each round's ten pool carriers plus one probe move it by eleven
— 11, 22, 33, 44, 55 — and nothing ever comes back. A roster that reused slots
would answer the same small number every round.

⚠️ **The cap is around 64 and it is a PROCESS budget, not a concurrent one.** A
fresh process registers 24 carriers at once with no trouble, slots 1 to 24, so
this is not a limit on how many may run together. It is a limit on how many may
ever be started.

**What it costs this library.** `threads`' suite churns pools across its carrier
tests, so the last three of them ran out of roster and reported work that never
ran: a join answering `-1`, `PoolRan` stuck at 0, and a `Job` that never
finished. The tests now ask for fewer carriers each, with a comment naming this
entry — the same treatment L-13's allocation case got, loudly rather than
silently. Nothing about the fault is worked around: a program that starts a pool
once, which is what a pool is for, will not meet it until it has started about
64 carriers over its lifetime.

⚠️ **THE CAP IS CONFIRMED BY ARITHMETIC ON A SECOND PROGRAM, WHICH IS WHAT
TURNED IT FROM A SLOT NUMBER INTO A COUNT.** L-13's narrowing program — 20
rounds, each starting **8** carriers and submitting **16** jobs — re-run on
0.8.3 under the machine:

| | |
| --- | --- |
| run 1 | **faults**, exit 70 |
| runs 2 and 3 | **192 wrong of 320**, identically, in *both* columns |

192 is not a race: it is the same figure twice in a row and the same figure for
the arithmetic column as for the text one, because a job that never runs leaves
both answers at zero. **320 − 192 = 128 jobs ran, which is 8 rounds of 16**, and
8 rounds of 8 carriers is **64 registrations**. So the roster is spent after 64
and every later round's workers take a refused `enter` and return having run
nothing.

⚠️ **AND THAT SAME PROGRAM RAN ALL 320 JOBS ON 0.8.2**, which is this entry's
one piece of evidence that the behaviour *changed*: three runs there reported
`integer wrong 0` of 960, and 320 jobs through 20 rounds needs **160** successful
registrations. ⚠️ **It is an inference and not a measurement** — the 0.8.2 keg is
uninstalled and no bottle is cached, so the control cannot be re-run, and this
entry does not claim 0.8.3 introduced the leak. What it claims is that a program
which registered 160 carriers one release ago stops at about 64 now.

⚠️ **The fault in run 1 is a SECOND symptom and is not explained by the cap.**
Exhausting the roster should answer a refusal, which this library's shim handles
by running nothing; `Uncaught: The program faulted.` is something else, it
appeared once in three runs, and it is recorded here unexplained rather than
folded into the count.

⚠️ **VERIFIED FIXED AGAINST A STAGED BUILD, AND THE VERIFICATION FOUND A FAULT
OF THIS LIBRARY'S INSTEAD.** On `~/workspace-copilot/algol24-staged/v0.8.4/` the
instrument answers **0 every round** where it climbed 11, 22, 33, 44, 55 and then
refused, with 120 registrations and no refusals; and the 20-round program reads
**0 wrong of 320** across four runs against 192 wrong and one fault in three.
⚠️ **But the reading written under that first result was wrong**, and the core
caught it from the numbers alone: `0` was called evidence that the roster
recognised an existing occupant, when `alg_carrier_enter` is **idempotent** and
had always answered a re-entering thread its own slot. Their discriminator — a
**brand-new** thread must be given 1 — exposed the real state:

| staged v0.8.4, before this library's fix | |
| --- | --- |
| main's slot before anything | **0** |
| a fresh thread, before then after entering | -1 then **1** — the runtime is correct |
| `carrier_here`'s shape on main, call 1 | answered 0, **main's slot now -1** |
| a fresh thread afterwards | given **0** — main's own slot, re-issued |

⚠️ **`alg_libthreads_carrier_here` was evicting the main execution from the
roster**, because `alg_carrier_enter` answers an existing slot rather than
acquiring one, and the unconditional `alg_carrier_leave (which)` then gave away a
slot the call never took. `CarriersRunWork` asks once per process and caches the
verdict, so **main was off the collector's roster from the first `Offload` in any
program** since that function was written, and a collection does not mark an
execution that is not on the roster. It also explains this entry's own 0.8.3
numbers better than its first reading did: call one evicted main and every later
call allocated fresh, which is the climb.

**Fixed here** by asking `alg_carrier_slot ()` before entering and answering that
where the thread already holds a slot. Main stays at 0 across ten asks and a
fresh thread is given 1. ⚠️ **And the guard this library proposed for it would
not have fired** — `which != carrier_slot` compares equal, the slot being its
own. The core's answer is to count the pair with a per-thread depth — one `leave` per
`enter`, the slot returning when the last one does — so that the obvious shape
stops being a trap rather than becoming a documented hazard. ⚠️ **No version is
named for it here on purpose**: it was staged as `0.9.0-dev.1` at commit
`b1a8a2f` and the core is renumbering it, and this file has named a release that
did not exist once already. **Nothing of this library's depends on it** — asking
`alg_carrier_slot ()` before entering is correct under either runtime — so the
number can be recorded when there is one to check against `git tag`.

**Why it matters beyond a test suite.** A long-running program that offloads in
phases — a world loader that starts carriers for a level and stops them between
levels, which is `prism`'s shape — reaches 64 in its seventh level and then
silently stops getting carriers, because `Offload` falls back to running the
body on the calling execution. Correct, and a sixth of the speed, with nothing
said.

### L-13 — a pure computation answers differently on concurrent carriers, when it allocates

**Status:** ⚠️ **CLOSED in 0.8.3, and verified here on the instruments that
produced the red** — which is the confirmation rule a schedule-sensitive defect
owes, and the rule this project learned by watching 0.7.3 report L-11 closed on
the one measurement that could not see what was left.

| 0.8.3, 320 jobs | `ALG_COLLECT_EVERY` unset / 0 / 1 / 200 | **0 wrong** at every point |
| --- | --- | --- |
| by carrier count | 1 / 2 / 4 | **0 wrong** at every point |

The same two sweeps read 8/6/11/8 and 0/1/4/7 on 0.8.2, so the instrument has
been seen red on the previous release and green on this one. ⚠️ **One sitting,
and the 0.8.2 keg is gone**, so it cannot be re-reddened here — a point's verdict
proved deterministic within a sitting and not between sittings, so read this as
one sitting's evidence rather than two.

Found on 0.8.1 compiled with `-DALG_CARRIERS`; the bytecode machine faulted
outright under the same load.

⚠️ **THE CAUSE, WHICH IS THE CORE'S ACCOUNT OF THEIR OWN SOURCE AND NOT A
MEASUREMENT FROM HERE.** `as_text` renders an Integer into one of **four
rotating scratch buffers** rather than allocating, and the main execution's set
was **one static array** that every carrier took, each carrier's execution
beginning with a null pointer. So two carriers rendering at once wrote into the
same buffer: `Str (I)` came back holding digits another carrier had just put
there, `'pool ' + Str (I)` was a different **length**, and a sum of lengths
disagreed with itself — in both directions, a replacement being shorter or
longer than what it replaced.

⚠️ **It accounts for all four measurements without explaining any of them
away**, which is the test this entry should be read against:

| measured here | what the cause says |
| --- | --- |
| wrong at every interval **including 0** | a plain race on a static, nothing to do with collection |
| **0 at one carrier**, 1, 4, 7 at two, three, four | four buffers, so collisions rise with carriers |
| pure arithmetic **0 of 960** across 8 carriers | nothing renders |
| the core's three approximations clean | `S := S + 'x'` never calls `Str` |

The gradient is the part the core says they would not have predicted, and 1, 4
and 7 is what a four-slot rotation gives. ⚠️ **What pointed at the renderer was
the transient-versus-growing-buffer difference**, not any of the sweeps on their
own — the sweeps ruled things out, and that one sentence said where to look.

**Two siblings came out of sweeping for the same family**, also the core's
account, also unreleased: the **literal intern table** is unguarded and
reallocs, so two carriers meeting a literal neither has interned yet can have
one grow the array while the other reads it — a use-after-free rather than a
wrong answer, and a torn insertion can answer a String pointing at nothing; and
the **built-in value table** appended without a lock, so one name can be
appended twice, which makes `Length = Length` **false**, those comparing by
identity.

⚠️ **THIS LIBRARY'S SUITE SITS ONE STEP FROM THE FIRST SIBLING, CHECKED RATHER
THAN ASSUMED.** The core said nothing here renders on a carrier, which is true —
the only carrier-run body touching text is `CarrierBody`, and it concatenates
two **literals** with no `Str` in it. But literals are the intern table's own
case, and that body does run on a carrier. It is safe only because it goes
through `CarrierStart`, where exactly one carrier runs while the main execution
waits in the join. Submitting that same body to the **pool** would contend, and
the window is a literal's first encounter — the shape that survives testing and
then fails when several carriers start at once.

A method that builds a String per iteration and sums the lengths answers a
**different total each time it is called**, when several carriers are running
guest work at once. The same method on one carrier is exact over the same
number of runs.

⚠️ **Each job disagrees with ITSELF, which is what rules out the measuring
program.** The reduction has one class whose `Run` calls its own `Total ()`
twice and stores both answers in its own fields. Nothing is shared with any
other job, nothing is accumulated across them, and the pool hands each handle to
exactly one carrier — a second call on a spent handle would raise, and the
status counter for raised work reads 0 throughout.

```
  disagreed: first 1494 second 1492
  disagreed: first 1493 second 1492
  disagreed: first 1490 second 1492
  disagreed: first 1492 second 1491
  ...
jobs 320  wrong 14
```

⚠️ **The deviation goes BOTH WAYS** — 1490 and 1491 below the true 1492, 1493
and 1494 above it — so it is not characters being lost. A `String`'s length is
coming back wrong.

**Narrowed to allocation, with the single-carrier control first.** One class,
two sums per job: one that allocates nothing and one that builds a String a
step.

| | integer sum wrong | String sum wrong |
| --- | --- | --- |
| 8 carriers, three runs of 320 jobs | **0 of 960** | **4**, then **13**, then **8**, of 320 each |
| 1 carrier, 320 jobs | **0** | **0** |

So arithmetic across carriers is clean and **allocation is not**, and more than
one carrier is required to see it.

⚠️ **AND THE FIRST VERSION OF THIS MEASUREMENT REPORTED "integer wrong 320",
WHICH WAS A WRONG CONSTANT AND NOT A FAULT.** The expected figure had been
written by hand as 60000 where the sum is 60100. The single-carrier control is
what exposed it, by being wrong in exactly the same way — a fault that appears
in the control as well as the experiment is in the instrument. The figures above
are from the corrected run.

**The collector is innocent, which is the first thing to know.** Swept on 0.8.2,
compiled with carriers, 8 carriers and 320 jobs a run:

| `ALG_COLLECT_EVERY` | unset | 0 | 1 | 50 | 200 |
| --- | --- | --- | --- | --- | --- |
| wrong of 320 | 8 | **6** | 11 | 7 | 8 |

Every point reproduces and **0 reproduces as readily as 1**, so it is not the
collection rate and not collection at all. That is the sweep L-11's lesson calls
for, run before any mechanism was guessed at.

**Two carriers are enough, and the rate rises with contention.** Same program,
same build, carrier count varied:

| carriers | 1 | 2 | 3 | 4 | 8 |
| --- | --- | --- | --- | --- | --- |
| wrong of 320 | **0** | **1** | 4 | 7 | 6–11 |

So it needs more than one carrier and nothing more exotic than two.

⚠️ **AND WHAT DISTINGUISHES THIS FROM A SHAPE THAT DOES NOT REPRODUCE IS THE
KIND OF ALLOCATION.** The core built three approximations and all three were
clean; theirs grows **one** String — `S := S + 'x'` — where this one makes a
**fresh transient per step** and drops it, roughly 400 short-lived allocations a
call, all immediately garbage. A growing buffer and the reuse of freed small
blocks are different paths. The core's own arithmetic is what exposed the gap:
1492 is not triangular at any n, because nothing here accumulates.

**What this costs.** `threads`' own suite is intermittently red in one of its
four configurations — 2 of 9 runs compiled with carriers — because one test had
a pool job that built Strings. That job now does arithmetic instead, which is
all that test ever needed; this entry is where the allocation case is recorded,
and the suite does not pretend to cover it. The reproduction is not in the
repository because it needs a compiled binary and the harness runs interpreted.

**Why this matters more than its size suggests.** Carriers exist for
computation, and `prism`'s stated use is meshing and world-loading — building
data. Almost nothing a carrier is for avoids allocating.

### L-11 — a dangling coroutine pointer compared by identity, which looked like a collector for three releases

**Status:** **CLOSED in 0.7.4**, verified here 2026-12-13, the same day it was
opened. Found here on **0.7.1** while fixing a liveness bug in `threads.a24`;
**reported closed in 0.7.3 and was not** — this entry's fourth account is the
first correct one, and the three wrong ones are kept below because each was
wrong in a way worth recognising again.

**The cause, from the core.** `closing_co` is a raw `ObjCoroutine *` compared by
**identity**. `alg_coroutine_close` saves and restores it around the resume, so a
cleanup that *raises* during a close jumps past the restore and leaves it naming
a coroutine that is already over. That is harmless until the body is handed out
again — after which the next coroutine allocated at that address satisfies
`closing_co == co`, and its first `Yield` reports
`A coroutine cannot yield while closing.` about a close that finished before it
existed. Releasing a body now forgets the pointer, which is the rule the runtime
already applied one layer down to its text cache: **any cache keyed on an
address must be dropped when the block is released.**

⚠️ **THAT EXPLAINS A SYMPTOM THIS LIBRARY RECORDED BEFORE ANYONE KNEW THE
CAUSE.** `A coroutine cannot yield while closing.` was one of the two symptoms
written down here under 0.7.2, about a close that had plainly finished. And the
test that named it — `Enter Is Refused Where Nothing Could Release The Section`
— is the one that raises out of a held section, so a raise through a close is
its own path; `Quiesce` closing a thread that still holds a lock is what left
the pointer dangling.

#### Verified here the way 0.7.3 should have been

The instrument that caught 0.7.3's false close is the instrument that confirms
this one. ⚠️ **The sweep that finds a schedule-sensitive defect is the sweep
that has to confirm its fix**, and a run at the default interval alone is what
let a wrong close through once already. On the installed 0.7.4 keg, against
`threads.a24` exactly as library v0.4.1 ships it:

| | runs | failed |
| --- | --- | --- |
| `ALG_COLLECT_EVERY` ∈ {0, 1, 50, 100, 200, 300, 400, 500, 1000, 5000, 10000, 40000, 50000} and the default, C loop | 560 | **0** |
| the same sweep, plus one top-level `var` — the shape that failed 100 of 100 on 0.7.3 | — | **0** |
| four more shapes (two `private function`s, `private var`, a local) at the default and at 1000 | 160 | **0** |
| the Algol-24 dispatch loop across five intervals | 150 | **1**, and it is this library's own — see below |
| a second sitting at 300, 400, 1000, 5000, 10000 and the default | 280 | **0** |
| the suite compiled through the C back end | 40 | **0** |

⚠️ **A second sitting is part of the check now**, because this entry's third
account was retracted for exactly that: a point's verdict was deterministic
within a sitting and not between sittings. And the red control came first — one
assertion inverted fails 5 of 5 under `algvm` 0.7.4 with exit 70 — so every zero
above is a measurement.

#### The three wrong accounts, and what each was wrong about

1. **Layout sensitivity around a coroutine `Close`.** The symptom read as
   position-dependence because any added top-level declaration moved it. It was
   the allocation schedule, which is downstream of the real fault.
2. **The machine's own collector mis-marking.** Right that the collector was
   *involved* and wrong about how. `ALG_COLLECT_EVERY=0` fixing it and
   `ALG_POISON=1` fixing it both pointed at marking — but a **withheld body
   cannot impersonate anything**, which is why poisoning hid a dangling-pointer
   fault just as cleanly. What settled it was a checker the core wrote asking,
   after marking and before sweeping, whether any live container still named an
   unmarked object. Marking had been correct the whole time.
3. **Closed in 0.7.3.** The missing safe point in `vm/dispatch.c` was real and
   its fix shipped, but it only changed *where* collections landed; it moved the
   default clear of the fault and the suite went green. See the verification
   above for what that cost and how it is prevented.

⚠️ **AND THE SHARPEST ARGUMENT THIS LIBRARY PRODUCED WAS GOOD REASONING FROM A
FALSE PREMISE.** Collecting at every safe point failing while never collecting
passes does establish that the *rate* is innocent and that reachability is at
fault. It does **not** establish that *marking* is at fault — a raw pointer
compared by identity is a reachability fault that no marking check can see.
Both projects agreed on the inference and both were wrong, which is the most
instructive thing in this entry: **an argument that correctly eliminates one
explanation has not thereby established the next one.** The step from "not the
rate" to "therefore the marker" was never argued; it was assumed because the
marker was the only mechanism either project had in view.

#### One failure in that table is this library's own, and is not a defect

The single red in 150 Algol-24-loop runs is
`Sleep Of Zero Gives Way Once And Does Nothing On The Main Carrier`, failing its
first assertion — a **10 millisecond wall-clock budget** over two no-op `Sleep`
calls. Measured: the two calls themselves cost **0 ms** even in that
configuration, so what exceeded the budget was a *collection* landing inside the
measured window, which at `ALG_COLLECT_EVERY=1` can happen anywhere. The
configuration runs the suite in 8.4 s against 0.17 s, about fifty times slow.
⚠️ **So that assertion is a claim about the processor's speed rather than about
`Sleep`**, and it belongs in `NOTES-THREADS.md` with this library's own faults
rather than here. It is recorded in this entry only so that the one red in the
table above is accounted for rather than left looking like a residue of L-11.

### L-12 — a class declared inside a body is `Undefined variable` under the C back end

**Status:** **CLOSED in 0.7.2**, verified here 2026-12-13, hours after it was
opened. The **core's DEF-41**, filed by them with a reproduction and measured
here the same day on **0.7.1**, where the C back end was the lone outlier.

⚠️ **Verified by compiling the thing that could not be compiled** — this
library's own `threads` suite, the six classes in test blocks being the reason
this entry existed:

```console
$ algc --compile --test --out=out threads.a24
$ cc -std=c11 -O2 -DALG_FFI -o suite out/*.c -lffi -lm
$ ./suite
[INFO] All 34 tests passed.
```

No warnings, where 0.7.1 gave one per class. ⚠️ **The core measured 29 of 33 on
the same code and that was its own link line**, not this library's: the four
failures were `Foreign calls are not available in this build`, which is a link
without `-DALG_FFI` — the shape its own CLAUDE.md warns about. Worth knowing
before reading a partial pass as a remaining fault.

**So a claim of this library's got wider rather than narrower**, which is rare
enough to note: `threads` is now green on the compiled back end **suite
included**, and it is the first unit here for which that distinction ever had
to be drawn.

⚠️ **It is not refused by name, which is what makes it a defect rather than a
documented limit.** The compile warns and goes on to emit a program that fails
at its first use of the class.

**Measured**, all three processors, on a class declared inside a procedure:

```console
$ algc prog.a24
value 42

$ algvm prog.a24
value 42

$ algc --compile --out=out prog.a24
[WARN] prog.a24:27: Undefined variable 'Derived'.

$ ./prog
Uncaught: Undefined variable 'Derived'.
$ echo $?
70
```

**What it costs this library.** `threads.a24` declares six classes inside test
bodies — `Trouble`, `Worker`, `Counter`, `Quiet`, `Poller` and `Selfish` — so
its **suite cannot be compiled**, one warning per class:

```console
$ algc --compile --test --out=out threads.a24
[WARN] threads.a24:1147: Undefined variable 'Trouble'.
[WARN] threads.a24:1293: Undefined variable 'Worker'.
[WARN] threads.a24:1334: Undefined variable 'Counter'.
[WARN] threads.a24:1426: Undefined variable 'Quiet'.
[WARN] threads.a24:1475: Undefined variable 'Poller'.
[WARN] threads.a24:1574: Undefined variable 'Selfish'.
```

⚠️ **This is the only unit it touches**, checked across all fourteen: every
other class in the library is declared at the top level, and `REFERENCE.md`
holds **no** class-in-a-body in any of its 127 examples. So what the back end
cannot run is this unit's **tests**, not its surface — a consumer program
declaring its `Thread` subclass at the top level compiles and runs correctly,
which is what the compiled claim for `threads` now rests on.

### L-10 — the VM does not restore the captured-cell array when a `try` unwinds into another frame

**Status:** **CLOSED in 0.7.1**, verified here 2026-12-13. Opened 2026-12-13
on **0.7.0** while building `threads.a24` and **diagnosed by the core the same
day**; `algvm` was the lone outlier.

⚠️ **IT WAS TWO DEFECTS, AND THE ACCOUNT BELOW NAMES ONE.** The cause recorded
here — `Unwind` not restoring `Cells` — is real and is fixed. Running this
library's suite against the machine then found a **second** miss: a class
declared in a body is one of the frame's locals, and the machine did not box
it, so in a frame that also declares nested subprograms every read of the class
name went through a box that was never made. That is what the last two of the
four failures were reporting as `Undefined property 'Held'`, and
`threads.a24` declares a `Thread` subclass inside a test block that also
declares nested subprograms — that shape exactly. Fourth site in the machine's
history to forget the cell, after the handler variable, the `for … in`
variable and a nested subprogram's own name.

**Verified here** on the file `algol24-vm` 0.7.1 bundles — `threads.a24`
exactly as library v0.4.0 ships it — rather than on a fresh reduction:

```console
$ algvm --test threads.a24
[INFO] All 33 tests passed.          # 0.7.0 failed 4 of 33
```

Run 20 times out of 20 green. ⚠️ **That is not a claim that `threads` is green
on the VM**, which **L-11** is about: the same file breaks if dead code is
added to it, so this green is a fact about one file and not a property of the
unit.

⚠️ **THIS ENTRY WAS FIRST WRITTEN UP AS A COROUTINE FAULT AND IT IS NOT ONE.**
It has nothing to do with coroutines, `finally`, `Close`, threads or this
library: it is a **plain `try`**, it is **pre-existing**, and it would have been
there in 0.6.1 for any program of the shape below. What is true is that
`threads.a24` is the first program in this repository to stand in front of it.

**The cause, from the core**, which has the machine's source and which this
library does not read: the VM's `Unwind` restores the frame depth, base, stack
pointer, running subprogram, code, constants and instruction pointer from the
try record, and does **not** restore `Cells` — the current frame's array of
captured cells. `DoReturn` restores it; `Unwind` never did. So a raise that
unwinds into a frame **other than the one it was raised in** leaves `Cells`
pointing at the raising frame's. Where the handler's frame captures and the
raising frame does not, `Cells` is the empty list, and reading a capture
indexes it.

**The reduction, the core's, verified here on both processors before being
written down:**

```algol24
procedure Deep ();
begin
    raise 'boom';
end

procedure Outer ();
begin
    var Held := 'captured';

    procedure Body ();
    begin
        try
            Deep ();
        except
            on e : String do WriteLn ('handler sees: ' + Held);
        end
    end

    Body ();
end

Outer ();
```

```console
$ algc  min.a24
handler sees: captured
$ algvm min.a24
Uncaught: Index 1 out of range 0..-1.
```

**It needs four things at once**, which is why 262 corpus cases never met it: a
nested subprogram that **captures**, a `try` **inside** it, a raise from a
**deeper** frame, and the handler **reading a capture**. Remove any one and it
passes — `conformance/0209` covers a captured handler variable raising in the
same frame, which is exactly the case that works.

**Measured here, and this is the part worth keeping:** the index is the **cell
index of whichever capture the handler reads**.

| the handler reads | `algc` | `algvm` |
| --- | --- | --- |
| the 1st capture | `sees: first` | `Index 1 out of range 0..-1.` |
| the 2nd capture | `sees: second` | `Index 2 out of range 0..-1.` |
| the 3rd capture | `sees: third` | `Index 3 out of range 0..-1.` |
| no capture at all | `sees: nothing captured` | `sees: nothing captured` |
| a raise in the **same** frame as the `try` | correct | **correct** |

⚠️ **So the "index tracks the number of statements in the cleanup" reading this
entry carried first was a coincidence**, and a misleading one: each extra
statement happened to reach one more capture. The statement count was never the
variable; the cell index was.

#### What it costs this library

**4 of `threads.a24`'s 33 tests fail under `algvm`** — the four whose cleanup
or handler reads a captured local after an unwind from a deeper frame. The unit
is green on the interpreter and on the compiled back end, and its six
`REFERENCE.md` examples run correctly on all three. ⚠️ **Nothing in the unit is
implicated and nothing in it was reshaped**, which the diagnosis settles: the
machine has the defect and this unit is merely the first caller to meet it.

#### The three clues, which all paid

Recorded because they were the whole of this library's contribution and the
core says each one was load-bearing in finding the cause:

1. **The empty collection.** `0..-1` is `Cells`.
2. **Substituting a bare `Yield ()` for `Sleep (0)` makes it pass.** The
   suspension has to happen in a frame **below** the body — in the body's own
   frame `Cells` is already right and there is nothing to restore.
3. **The blamed line is innocent.** Diagnostics above `threads.a24:381` print
   `this is a BodyThread with 6 fields` and list them, because the location is
   recovered from the instruction pointer *after* the damage.

⚠️ **And the eight shapes this library eliminated were all correct
eliminations**, which is worth knowing because they looked like wasted effort
at the time: every one of them either raises in the capturing frame itself or
has no capture for a handler to read. They are kept here as the record of what
the fault is **not** — a coroutine body capturing a local; captured state
touched by a `finally` during a close; a close driven from inside a `try` with
both an `except` and a `finally`; `this` read after a close; a bound
`this.Execute` closed from a sibling method; `Exit` from inside a `try`
carrying a `finally`; a cleanup of one to six statements unwound from a deeper
frame; and a waiting verb in a second unit, with and without writing a field
before giving way.

⚠️ **What this library could not do is the last step, and the boundary is the
point.** Nine shapes narrowed it to four co-occurring conditions and three
true clues; naming `Cells` needed the machine's source, which `CLAUDE.md`
puts out of bounds. That is the arrangement working rather than failing — the
consumer reports, the core diagnoses.

**Not worked around.** `RunDeferred` was rewritten mid-investigation to take a
batch and clear the queue before running any of it, but that is a genuine
re-entrancy improvement that stands on its own and it did not change this
failure.

⚠️ **The same 1-against-2 shape as [L-9], with the sides swapped.** That one
has the interpreter alone; this one has the VM alone. Between them they are the
argument for running every probe on all three processors rather than on the
development default.

### L-9 — an `except` arm's variable writes through to the enclosing scope, interpreted only

**Status:** **CLOSED in 0.7.1**, verified here 2026-12-13. Opened 2026-12-13
on **0.7.0**, where **the interpreter was the only outlier** — the same
1-against-2 shape as the `for … in` per-pass variable that 0.6.0 fixed, with
the sides swapped.

⚠️ **[STM-017] now states the scoping outright**, by the derivation this entry
argued from rather than by adjudicating a case, which is the better outcome of
the two: the rule is readable without reconstructing it from [STM-023],
[VAR-007] and [DCL-008].

**Verified here** on the three-line reproduction below, both processors:

```console
$ algc l9.a24
arm saw: a string
after: 42   is Integer: true
```

The arm binds its own `Err`; the enclosing `Err` keeps both its value **and
its type**. Interpreted on 0.7.0 that second line read `after: a string` with
`is Integer: false`. ⚠️ **The library's own guard stays**: CLAUDE.md's "do not
reuse a name between a handler arm and its enclosing scope" is now a
readability rule rather than a correctness one, and is worth keeping as one.

**Found by being bitten rather than by looking.** A probe of the coroutine
refusals declared `var E : Any` for the coroutine and caught with
`on e : String`. Identifiers are matched case-insensitively [SRC-011], so those
are one name — and interpreted, the handler overwrote the coroutine with the
message String, after which `E.Close ()` answered
`Undefined property 'Close'.` rather than `A coroutine cannot close itself.`
⚠️ **That was read as a coroutine defect for several minutes**, which is why
the reproduction below is three lines rather than a hundred.

**Measured.** Three shapes, each run on all three processors:

```algol24
// r1 -- an outer variable of the same name
var E := 'untouched';
try raise 'boom'; except on e : String do E := E; end
WriteLn (E);
```

```algol24
// r2 -- no outer variable at all: does the arm's name leak?
try raise 'boom'; except on Leaked : String do WriteLn ('arm: ' + Leaked); end
WriteLn ('after: ' + Str (Leaked));
```

```algol24
// r3 -- the damaging shape: an accumulator silently changes type
var Count := 0;
procedure Hit (); begin Count := Count + 1; end
try raise 'boom'; except on Count : String do Hit (); end
WriteLn ('Count = ' + Str (Count));
```

| | `algc` interpreted | `algvm` | compiled |
| --- | --- | --- | --- |
| r1 | `boom` | `untouched` | `untouched` |
| r2 | `arm: boom` then `after: boom` | `Undefined variable 'Leaked'.` | `Undefined variable 'Leaked'.` |
| r3 | `Count = boom1` | `Count = 1` | `Count = 1` |

So interpreted, `on X : T do` does not bind a variable scoped to the arm at
all: it **assigns into the enclosing scope**, creating the name where there was
none and overwriting the value — and the type — where there was one. The VM and
the C back end both scope it to the arm and refuse the name afterwards.

⚠️ **r3 is the one that matters.** An Integer accumulator came back holding
`boom1`: the handler replaced `0` with a String and `Count + 1` became
concatenation. Nothing is raised, nothing is warned, and the program carries on
with a variable whose type silently changed — in a language where
[VAR-006] says a written type is not a suggestion. A handler is also the one
place a name like `e` is conventional, so colliding with an outer `E`, `e` or
`Error` costs nothing to do by accident.

**Why this is a defect, and why the right answer is DERIVABLE rather than a
judgment call.** This entry first said only that two of three processors cannot
both be right, which left the rule looking like a decision somebody had to
make. ⚠️ **It is not a decision — the specification already forces one
answer**, by an argument the core supplied on 2026-12-13 and which was checked
here on both processors before being written down:

1. **Three arms may share one name.** `on e : Alpha`, `on e : Beta` and
   `on e : String` on one `try` is legal and prints `beta` then `survived`,
   because [STM-023] refuses a duplicate **type** on one `try` and says nothing
   about a duplicate name.
2. **Two declarations of one name in one scope are refused.** `var e := 1;`
   followed by `var e := 2;` answers `'e' is already defined.` [VAR-007] — in
   every scope as of 0.6.1.

So if a handler's variable were a declaration in the **enclosing** scope, the
legal `try` in (1) would be one name declared three times in one scope, which
(2) refuses. The only reading consistent with both is that **each arm scopes
its own variable** — which is exactly [DCL-008]'s treatment of a `for`
variable, one statement along. ⚠️ **And the interpreter escapes [VAR-007] only
because it ASSIGNS rather than declares, which is the defect itself.**

So `algvm` and the C back end are right, this is not a choice between two
defensible readings, and [STM-017] needs a **sentence** rather than a decision.
An arm variable scoped to its arm is also what every handler in
`REFERENCE.md` and in the thirteen units already assumes.

**What it costs this library today: nothing, checked rather than assumed.**
The whole suite is green on 0.7.0 and the 121 reference examples are unchanged,
so no `on` arm here collides with an enclosing name. The exposure is **ahead**
of us: `threads.a24`'s third test is *"`WaitFor` raising what ended
`Execute`"*, which is written with a handler, and a `Thread` holding an
`Error` field is the obvious shape for carrying a dead thread's reason. So this
was found one unit before it would have been paid for.

⚠️ **And it is a reason to run the probes on three processors rather than
one.** Every coroutine measurement taken for `threads.a24` agreed across all
three; this is the single thing that did not, and running only `algc` — the
development default, and what `./test.sh` uses — would have recorded the
interpreter's answer as the language's.

**Confirmed independently.** The core reproduced all three shapes on
2026-12-13, interpreter the outlier in each, and supplied the derivation above.
The fix is the compiler's; this entry stays open here as the filed record.

### L-8 — a resolution error printed no location, where [ERR-005] promises one

**Status:** **CLOSED in 0.6.1**, verified here 2026-12-12 on both processors
against an expectation **written down before the release**, which is the only
version of that worth having. Opened and measured on 0.6.0.

⚠️ **Every row of the recorded expectation was met.** All eight duplicate
shapes now give one message — [VAR-007]'s `'X' is already defined.` — with a
line and a caret under the offending name, and `algvm` agrees row for row:

```console
$ algc t8_two_params.a24
[ERROR] t8_two_params.a24: 'A' is already defined.
[ERROR] 1 | procedure P (A : Integer, A : Integer);
[ERROR]   |                           ^
```

The caret is under the **second** `A`, which the expectation named
specifically. `Already a variable with this name in this scope.` is **gone**:
no probe produces it. Both negative controls are **unchanged** — a counted
`for var I` shadowed in its body still prints `9 9`, a local shadowing a global
still prints `2` — which was the half most at risk, the fix sitting on every
declaration's path.

⚠️ **And the other refusals located too, which this entry was really about.**
Checked beyond the eight, since the finding was never only about duplicates:

| | |
| --- | --- |
| `super` in a class with no superclass | line 4, caret under `super` |
| `goto` a label not in scope | line 2, caret under `goto` |
| `Exit` inside a `finally` | line 6, caret under `Exit` |

That last one is the refusal this library first mis-reported as a fault in
`finally` itself. It now carries the excerpt every other static refusal always
had.

⚠️ **And the whole suite is unchanged on 0.6.1** — thirteen units, zero
failures, `reference: 121 examples run, 0 wrong`, `example: 24 lines, identical
interpreted and both ways compiled`, byte-identical to the 0.6.0 run. Checking
what a fix did **not** change is the other half of closing one.

**What it was, as recorded while open:** measured on 0.6.0, on the interpreter
and the bytecode machine alike. ⚠️ **Predates 0.6.0 and is not about `finally`** —
this library found it in `finally`'s new refusal and reported it as a fault in
that, and the core corrected the scope: the **Resolver locates none of its
refusals**, of which it counts twenty-six. The four `finally` ones are
consistent with the other twenty-two.

**[ERR-005] is explicit**, read at `5698b19`:

> A **parse** or **resolution** error prints a three-line excerpt naming the
> file, the line and the offending token, and then the message

A parse error does. A resolution error prints the sentence alone:

```console
$ algc syn.a24                      # parse: located, per the rule
[ERROR] syn.a24: Expect ';' after expression.
[ERROR] 3 |     if A then A := 2 else A := 3;
[ERROR]   |                    ^

$ algc dup.a24                      # resolution: no file, no line, no caret
Uncaught: Already a variable with this name in this scope.
```

Four measured here, each in its own two-line program, `algc` and `algvm`
agreeing:

| what was written | what is printed |
| --- | --- |
| `super.M ()` in a class with no superclass | `Can't use 'super' in a class with no superclass.` |
| `goto Nowhere;` with no such label | `No label 'Nowhere' is in scope.` |
| `Exit` inside a `finally` | `Can't leave a 'finally' by 'Exit'.` |

**And the duplicate-declaration family, which is where the second
inconsistency is.** Seven shapes, each in its own small program, measured here
on 0.6.0:

| what was written | what is printed |
| --- | --- |
| `var X` twice, **top level** | `'X' is already defined.` |
| `var M` then `function M`, **top level** | `'M' is already defined.` |
| `function Twice` twice, **top level** | `'Twice' is already defined.` |
| `class C` twice, **top level** | `'C' is already defined.` |
| `var Y` twice **in a block** | `Already a variable with this name in this scope.` |
| `var Z` twice **in a procedure body** | `Already a variable with this name in this scope.` |
| a parameter `W`, then `var W` in the body | `Already a variable with this name in this scope.` |
| two parameters both named `A` | `Already a variable with this name in this scope.` |

⚠️ **The split is global scope against every local one, and it holds across
kinds.** Two messages, not three: `var`/`var`, `var`/`function` and
`class`/`class` all take the **named** message at the top level, while a block,
a procedure body, a parameter shadowed by a local and two same-named parameters
all take the **nameless** one.

**Two negative controls, so nobody reads the above as a gap in the check.**
Shadowing across scopes is legal and silent, correctly:

| | |
| --- | --- |
| a counted `for var I`, with `var I` in its body | accepted, prints `9 9` |
| `var G` at the top level, `var G` in a block | accepted, prints `2` |

⚠️ **ONE FAULT READS TWO WAYS, AND THE LESS USEFUL MESSAGE IS ON THE
COMMONER PATH.** The top-level message at least names the identifier, and the
top level is where two declarations are easiest to find by eye; the message
that names **nothing** — not the identifier, not either site — is the one
inside a body, which is the commoner case and the place a reader has least
context. Neither carries a line. So there are **two** inconsistencies and they
compound: the location gap, and a split in how much the message says. The pair
is the argument rather than either half.

This library and the core each measured one half and neither had measured the
other's, which is how the split was found at all.

⚠️ **THE CAUSE IS NOT RECORDED HERE, DELIBERATELY.** The core offered an
account of its own source — a duplicate check skipped at global scope, with a
separate pre-pass over top-level declarations, named sites and all. That is its
reading of its own code, and it is not in this entry: **nothing here reads the
Resolver**, because this project does not open the implementation to work out
how something behaves. Every row above is what two processors printed.

⚠️ **That is not scepticism, it is what makes this report worth having.** If
this library explained the compiler's internals in its own defect list, its
reports would stop being independent evidence and become a second copy of the
core's. It also means **nothing in this entry needs retracting if the cause
turns out to be elsewhere** — it claims only the behavior. The core's own
prediction from its reading, that the nameless message is unreachable at the
top level and the named one unreachable below it, is what all eight rows say.

⚠️ **A RUNTIME error is located, which is what makes this look like an
oversight rather than a policy.** `WriteLn (Undefined);` answers
`Undefined variable 'Undefined'.` followed by `at undef.a24:2` — a different
shape from the excerpt, and correctly so, since [ERR-005] governs the front
end. So of the three kinds, only resolution says nothing about where.

**Why it matters to a consumer of this library:** a duplicate name has two
sites and the message names neither, so in a unit of two thousand lines the
reader is told that something is defined twice and left to find both. The
`finally` case has the same shape — a program with several cleanups is told one
of them jumps out.

⚠️ **The check itself is CORRECT and static, which this library verified
before reporting it.** A `finally` containing `Exit 2;` inside a function
nobody calls still refuses the program, and the `WriteLn` in `main` never runs.
So the fault is the diagnostic's shape and not the rule's timing.

⚠️ **No gate could have caught it, and the corpus pinned it.** The core
reports that `conform.sh` compares recorded fixtures and every fixture in this
family was transcribed from actual output, so the corpus agrees with the
implementation rather than with the rule; `spec/spec.sh` checks that a citation
resolves, not that a sentence is true.

**Not this library's to fix, and there was a real fork** — either the Resolver
learns to locate its refusals, or [ERR-005] is wrong to promise it.

⚠️ **The core reports it FIXED, and this entry stays OPEN until a release can
be measured.** The fix is the first branch: the Resolver locates its refusals.
That is reported from the core's working tree, not from anything installable,
and this repository's rule is to verify a fix before closing it and to check
what it did not change. **Re-run the eight shapes and the two controls above on
the release that carries it** — **0.6.1**, which the core says is a
defect-fix release ahead of 0.7.0 — and close this then.
⚠️ **Check the second inconsistency separately**: locating the refusals does
not by itself reconcile the two messages, so a duplicate `var` may still say
nothing about which name it means. **Asked, and the core reports BOTH halves
fixed** — it had intended both, and it re-measured these nine rows rather than
asserting it.

**So the expectation to check on 0.7.0 is concrete**, which is the point of
writing it down before the release rather than after. The core's measurement,
to be reproduced here:

| what was written | expected |
| --- | --- |
| all seven duplicate shapes above | **one** message, [VAR-007]'s `'X' is already defined.`, **with** a line and a caret under the offending name |
| two parameters both named `A` | the caret under the **second** `A` |
| `Already a variable with this name in this scope.` | **gone from the language** |
| the two negative controls | **unchanged** — still accepted, still silent |

⚠️ **The controls are the half most at risk and the reason to run them.** The
core reports the fix sits in `DeclareBinding`, which every declaration goes
through — so a wrong guard there would refuse **legal shadowing**, the
commonest shape in the language. Checking what a fix did not change is this
file's standing rule and this is the case it was written for.

⚠️ **AND THE CORE'S ACCOUNT OF WHY ITS CORPUS HID THIS IS THE SAME LESSON AS
H-5 BELOW.** It reports eleven recorded fixtures that had to gain the excerpt
they should always have carried, and **four cases that turned out to be EMPTY
PROGRAMS expecting `exit: 0`** — all of them resolution errors, so nothing ever
printed a diagnostic to compare against. A case that cannot fail reads
identically to a passing one in every report. That is the shape H-5 has here:
78 `math` tests green about C they never ran. Two projects, two gates, one
failure mode — **a green result is not evidence until it has been seen red.**
That account is the core's measurement of its own corpus, not this library's.

⚠️ **AND THERE IS A SHARPER VERSION, WHICH THIS REPOSITORY IS EXPOSED TO.**
The core's eleventh fixture was the `finally` refusal it recorded **the day
the breakage was reported**, transcribed from the output of an
already-broken implementation — while correctly following the rule that says
to copy output rather than retype it. Its own statement of the lesson is
better than "the corpus pinned the bug": **copying output is right for
avoiding a typo and worthless for checking a claim, and nothing in the advice
says which of the two you are doing.**

⚠️ **`check-reference.py` has the same shape.** `REFERENCE.md`'s 121 examples
are verified by running each one and diffing against the output recorded beside
it, and `CLAUDE.md` requires that the stated output be what it actually
printed. That catches a drift, a typo and a rename — the `graph` bulk-rename
case is on record as caught exactly that way. It cannot catch an example
recorded from a unit that was wrong at the time: the diff would agree forever.
**So a recorded output is evidence of agreement and never of correctness**, and
the only thing that makes one of these examples a check is that whoever
recorded it knew the right answer independently.

⚠️ **AND THE SHARPEST FORM IS NOT A MISSING ANSWER BUT AN UNREAD ONE**, which
is the core's finding about its own corpus applied here. Its [ERR-005] case was
not one where nobody knew the right answer: the rule and eleven fixtures
contradicting it sat in the same file, often on the same screen, both halves
machine-readable, and no script ever compared them.

**This repository has the same structure in `REFERENCE.md`**, read out of
`check-reference.py` rather than assumed — its own header says it: *"A
```algol24 block NOT followed by a ```console block is a Declaration
excerpt"*, and those are **skipped**. So every documented signature in the
reference is unread by every check here, while the real one sits in a `.a24`
file beside it. `CLAUDE.md` already names this as sharp — *"a documented
signature must be the real one, parameter names included"*, because named
arguments make `Line (X1: 10, …)` a call a reader may write from the
reference — and a wrong parameter **name** breaks no example, since every
example calls positionally.

**Measured 2026-12-12, and the exposure is structural rather than actual.**
Across `REFERENCE.md`: **171** Declaration excerpts, **194** signatures
carrying parameters, and **0** documented parameter names that appear nowhere
in any unit as a parameter. ⚠️ **That check is COARSE and should not be read
as more than it is** — it asks whether each documented name exists somewhere,
not whether it is on the right routine in the right position, so it would miss
two routines' parameters transposed. A real check is buildable: extract each
Declaration's signature and compare it against the declaration in the unit.
That is a new gate rather than a fix, and not this entry's to add.


### L-6 — `New` did not check its argument count, and the two processors disagreed

**Status:** **CLOSED in 0.3.2**, verified 2026-11-12. Found on 0.3.1 while
verifying the reflection release against `REPORT-CONCURRENCY.md`.

⚠️ **The fix matches the written form in both shapes, which is more than
"gives an error now".** [RT-034]'s promise is that `New` answers exactly what
a written construction answers, and that is two different sentences depending
on whether the class has one constructor or an overload set. Both now agree,
interpreted and compiled:

| | `New`, interpreted | written form, interpreted |
| --- | --- | --- |
| one constructor, no arguments | `Expected 1 arguments but got 0.` | `Expected 1 arguments but got 0.` |
| one constructor, two arguments | `Expected 1 arguments but got 2.` | `Expected 1 arguments but got 2.` |
| an overload set, count matching neither | `No matching signature for Needs.` | `No matching signature for Needs.` |

**And selection still works through it**, which a fix that merely counted
arguments could have broken: a class with `Init (A)` and `Init (A, B)` answers
105 through `New (Two, [5])` and 1056 through `New (Two, [5, 6])`, the same as
the written calls. A wrong argument *type*, a non-List `Args` and a type
rather than a class are all still refused with their own sentences, and the
other five built-ins are byte-identical to their 0.3.1 output. What follows is
the original report.

[RT-034] says of `New` and `SetMember` that "**both answer exactly what the
written form answers**", and that `New` "selects among the constructors on the
argument values like a written construction [FUN-013]". The interpreter does
not apply the arity check to `New`. Reproduction, a class whose only
constructor takes one argument:

```console
$ algc l6.a24                                   # interpreted
Index 0 out of range 0..-1.
1
$ algc --compile --out=out l6.a24 && cc -std=c11 -O2 -o l6 out/*.c -lffi && ./l6
Expected 1 arguments but got 0.
Expected 1 arguments but got 2.
```

| `New (Needs, …)` where `constructor Init (Arg : Integer)` | interpreted | compiled |
| --- | --- | --- |
| `[]` — too few | **`Index 0 out of range 0..-1.`** | `Expected 1 arguments but got 0.` |
| `[1, 2]` — too many | **answers an instance, `W` = 1** | `Expected 1 arguments but got 2.` |
| `['x']` — wrong type | `No matching signature for Needs.` | `No matching signature for Needs.` |

**Two faults, and the second is the worse one.** Too few arguments leaks an
internal subscript error in place of the specified sentence — the message is a
subscript of an empty range, `0..-1` being the shape an empty `Args` has, which
is as much as can be said without reading the implementation. Too many
arguments is **not refused at all** interpreted: the extra is discarded and a
plausible instance comes back, which is the shape of fault that reports
success. Only the wrong-*type* case goes through selection, so `New` is
checking types and not counts.

**It is `New` alone, not constructor arity generally.** The written form is
correct interpreted, and so is `Invoke`, which is the same question asked of a
method:

| interpreted, one-argument target | answers |
| --- | --- |
| `Needs ()` — written | `Expected 1 arguments but got 0.` |
| `Needs (1, 2)` — written | `Expected 1 arguments but got 2.` |
| `Invoke (N, 'M', [])` | `Expected 1 arguments but got 0.` |
| `Invoke (N, 'M', [1, 2])` | `Expected 1 arguments but got 2.` |
| `New (Needs, [])` | **`Index 0 out of range 0..-1.`** |
| `New (Needs, [1, 2])` | **silently answers an instance** |

So the check exists in the interpreter and `New` is the one path that does not
reach it.

⚠️ **This is the first divergence between processors inside reflection, which
is the thing this library argued could not happen.**
`PROPOSAL-REFLECTION.md` made the structural case for reflection over
coroutines on exactly this ground — reflection "lives in the shared **object
model**", so "one implementation, which all three inherit" — and measured a
property failure byte-identical between the two processors to show it. That
argument holds for the other five built-ins: `Fields`, `TypeOf`, `Member`,
`Invoke` and `SetMember` were compared across a class with inheritance, an
overload set, a property, a private method and an untyped field, and the
interpreted and compiled output is byte-identical. `New`'s argument handling
is the exception, and it sits in the call machinery rather than in the object
model, which is consistent with the argument rather than against it.

**Where the library would meet it.** A deserializer built on [RT-034] calls
`New (T, [])` to make a blank instance before filling it with `SetMember`.
Where the class declares a constructor taking arguments, that call is the
too-few case — so the diagnostic a library would show a user for "this class
cannot be made blank" is currently an internal subscript error interpreted and
the right sentence compiled. Nothing here is built on it yet; the conformance
corpus covers a wrong type (`0222`) and a non-List (`New (Thing, 3)`) but not
a count mismatch, which is why it passes.

### L-5 — `System.WriteLn` took one argument compiled and any number interpreted

**Status:** **CLOSED in 0.3.2**, verified 2026-11-12. Found on 0.3.0 while
porting a star chart into `examples/stars.a24`, and unchanged on 0.3.1.

The C back end now takes the qualified spelling variadically, so [RT-001] and
[MOD-011] hold on both processors. Measured across the counts the old boundary
cut at, plus mixed types, with `System.Write` and the unqualified spelling
alongside — **identical interpreted and compiled**:

```console
                          # System.WriteLn ();
one                       # System.WriteLn ('one');
ab                        # System.WriteLn ('a', 'b');
a42b                      # System.WriteLn ('a', 42, 'b');
x12.5truey                # System.WriteLn ('x', 1, 2.5, True, 'y');
ab                        # System.Write ('a', 'b'); System.Write (#10);
unqualified still fine
w1
```

⚠️ **This is what unblocks compiling a `graph` program that reports to the
console.** `graph` shadows `Write`/`WriteLn`, so the qualified spelling is the
only console route such a program has, and it was the one the back end
refused. `examples/stars.a24` still concatenates its one console line into a
single argument — that is now a style rather than a workaround, and the
comment naming this entry should go when anything else touches the file. What
follows is the original report.

The qualified spelling of a variadic built-in refuses more than one argument
in the C back end, and runs interpreted:

```console
$ algc q.a24                          # System.WriteLn ('a', 42, 'b');
a42b
$ algc --compile --out=out q.a24
Uncaught: A call to 'System.WriteLn' is not supported by the C back end yet.
```

Measured on 0.3.0, the boundary being exactly one argument:

| | interpreted | compiled |
| --- | --- | --- |
| `System.WriteLn ()` | ✓ | ✓ |
| `System.WriteLn ('a')` | ✓ | ✓ |
| `System.WriteLn ('a', 'b')` | ✓ | **refused** |
| `System.WriteLn ('a', 42, 'b')` | ✓ | **refused** |
| `System.Write ('a', 'b')` | ✓ | **refused** |
| `WriteLn ('a', 'b')` — unqualified | ✓ | ✓ |

**The specification says both halves of this should work.** [RT-001] says
`Write` and `WriteLn` "take any number of values" and so "can never fail this
way at all", and [MOD-011] says the qualified spelling always reaches the
built-in — "which is what makes taking a name over safe: nothing is put out of
reach." The interpreter obeys both. The C back end puts exactly that out of
reach, so the processors disagree and the interpreter is the one matching the
specification. The conformance corpus has the construct already:
`0187-declaring-a-builtins-name.a24` calls `System.Write` and
`System.WriteLn ()`, but never with two arguments, which is why it passes.

⚠️ **It lands on `graph` programs specifically, and that is not a
coincidence.** `graph` shadows `Write` and `WriteLn`, so `CLAUDE.md` requires a
graph program to reach the console through `System.WriteLn` — which makes this
the one spelling such a program has, and the one the compiler refuses. A
`graph` program that reports more than a single value to the console therefore
runs interpreted and cannot be compiled at all. `graph`'s *own* variadic
`WriteLn ('a', 'b')` compiles fine; it is a unit-declared subprogram rather
than a built-in, so only the console route is affected.

**The library is not working around this silently.** `examples/stars.a24`
builds its one console line by concatenation —
`System.WriteLn (Str (A) + ' … ' + Str (B))` — because a single argument
compiles, and says so in a comment naming this entry. Nothing else here calls
the qualified spelling with more than one argument; checked across all ten
units and every example.

### L-4 — a warning went to stdout, where it mixed with the program's output

**Status:** **CLOSED in 0.3.2**, verified 2026-11-12. Reported 2026-09-04 and
open across 0.1.5, 0.1.6, 0.2.4, 0.3.0 and 0.3.1 — the longest-lived entry
here, and by the end it had four triggers.

⚠️ **All four moved, and the fix is narrow: every warning is still emitted,
with the same text and the same line number, on stderr instead.** A fix that
silenced any of them would have been worse than the defect. Measured with the
streams separated:

| trigger | stdout | stderr |
| --- | --- | --- |
| an overload settled at run time | `int` / `str` | `[WARN] …:6: 'Same' selects among 2 overloads at run time.` |
| a member hiding a visible extension | `99` | `[WARN] …:12: 'Size' is a member of Box, …` |
| an Integer handed to `and` | `3` | `[WARN] …:1: an operand of 'and' is an Integer, where '&', '|' and '~' …` |
| an `Any`-receiver extension against a member | `my own` | `[WARN] …:12: 'Describe' is a member of Report, …` |

**Two consequences worth recording, because both were live constraints.**

1. ⚠️ **The reflection unit's naming is no longer governed by this.** Its
   surface is all extensions [MOD-015], so any exported name a consumer also
   used as a member printed a line in *their* stdout — which ruled out
   `Describe`, `Equals` and the other obvious names. The warning still fires,
   correctly, but on stderr, so a clash now costs a diagnostic rather than a
   corrupted program. `NOTES-REFLECTION.md` §3 records the change.
2. ⚠️ **`check-reference.py` and `examples/check.sh` are no longer exposed.**
   Both compare a program's output byte for byte, so a single legitimately
   ambiguous overload anywhere in a unit would have broken them. That is why
   the entry mattered to this repository beyond tidiness.

**H-3's last defect-shaped edge goes with it.** 0.1.6's Integer-to-`and`
warning closed most of that hazard and its stream was the residue; the hazard
itself stands, `6 and 3` still being **3** by [EXP-010] rather than 2, which is
specified behavior the library defends against rather than anything to fix.

What follows is the original report, kept for the four triggers' detail.

⚠️ **The fourth trigger, measured on 0.3.1** — a consumer's own member of the
same name as a visible extension, with the streams separated:

```console
$ algc clash.a24 2>/dev/null
[WARN] clash.a24:14: 'Describe' is a member of Report, so the extension of that name is not reached.
member wins: my own
$ algc clash.a24 2>&1 >/dev/null
                                   # stderr is empty
```

This one is the library's problem rather than a consumer's mistake: the
reflection unit's whole surface is extensions [MOD-015], so any name it
exports that somebody uses as a member prints a line in *their* program.
`NOTES-REFLECTION.md` §3 records it as the governing naming constraint.

⚠️ **0.1.6 added a THIRD trigger**, and a common one: handing an Integer to
`and` or `or` warns, naming the new bitwise operators, and that warning goes
to stdout like the others. The warning itself is a good addition and closes
most of H-3; its stream is this defect. No unit here triggers it, checked by
compiling each of the ten.

**Still open on 0.2.4**, re-verified by running `WriteLn (6 and 3)` with the
two streams captured separately: the warning arrives on **stdout** with `3`
after it, and **stderr is empty**. Unchanged across 0.1.5, 0.1.6 and 0.2.4.

An overload the compiler cannot settle statically still warns — correctly,
since [ERR-010]'s dynamic selection really does happen when argument *types*
decide — but the warning is written to **stdout**:

```console
$ algc q.a24 2>/dev/null
[WARN] q.a24:2: 'Same' selects among 2 overloads at run time.
[WARN] q.a24:3: 'Same' selects among 2 overloads at run time.
int
str
```

Nothing at all arrives on stderr. A diagnostic conventionally goes there, and
here it matters concretely: this repository's `check-reference.py` and
`examples/check.sh` compare a program's output byte for byte, so a single
legitimately ambiguous overload anywhere in a unit would break them — and
would corrupt the output of any program that pipes or diffs its own.

#### 0.1.5 gave it a second trigger, and this one the library will meet

Extension functions [FUN-015] brought a new warning with them: where a member
hides an extension that is visible, [ERR-010] names the class that took it.
That diagnostic is the right one to have — it closes the silent capture a class
could otherwise perform by adding a member in a later version — and it is
written to **stdout**, the same way:

```console
$ algc e2.a24 2>/dev/null
[WARN] e2.a24:19: 'Size' is a member of Box, so the extension of that name is not reached.
99
```

Nothing on stderr, measured the same way as the overload warning above.

**How much likelier, measured.** Narrower than it first looked. The check is
**receiver-type aware**, not name-only: a `Contains` extension declared on
`String` does not disturb `Map.Contains`, and prints nothing.

```algol24
extension function Contains (S : String, What : String) : Boolean;
…
WriteLn (M.Contains ('k'));          // a Map -- silent
WriteLn ('hello'.Contains ('ell'));
```
```console
true
true
```

So the collision has to be on the *same* receiver type — an extension on
`String` against a member of `String`, not against any member anywhere. That is
a much smaller target than the first reading of [EXP-022] suggested, and it is
why `strings` could take `Trim`, `Upper`, `Lower`, `Repeat`, `Split` and `Join`
without provoking anything: none is a member of `String` or of `List`, and all
91 class member names across the library were checked against the six.

It remains worse than the original trigger, because the original needs a
program to declare two same-arity overloads of one name — which this library
does not do at all — where this one needs only a name a future version of some
class might add as a method. That is exactly the capture the diagnostic exists
to announce, so the diagnostic is right and only its stream is wrong.

It bites this repository twice over, because `check-reference.py` and
`examples/check.sh` both compare a program's output byte for byte. A reference
example that happened to collide would not merely look untidy; it would fail
the suite, and the failure would read as a wrong answer rather than as a
diagnostic on the wrong stream.

The library's defence: keep an extension's name clear of the members of its own
receiver type, and audit rather than discover. Done for `strings` and recorded
in `finished/PLAN-STRINGS.md`; a consumer importing `strings` beside `graph`, and using
`List`, `Map` and `Buffer` members throughout, prints only its own output.

That is a defence against a symptom, which is why the entry stays open. A
diagnostic belongs on stderr, and until it is there, every program built on an
extension-exporting unit carries the risk that a later version of some class
starts narrating into its output.

---

### L-2 — overload selection warned even when arity made it unambiguous

**Fixed in 0.1.4**, verified 2026-09-04.

Arity now settles the choice statically and silently:

```algol24
procedure Bump (By : Integer);              // global
procedure Bump (T : Thing, By : Integer);   // object first
```
```console
global bump 5
7
```

Not a warning anywhere, where 0.1.3 warned at every call site. And the fix is
the narrow one that was wanted rather than a blanket silencing — an overload
whose arities match, so that argument types really do decide at run time,
still warns exactly as [ERR-010] requires:

```console
[WARN] q.a24:2: 'Same' selects among 2 overloads at run time.
```

What it unblocks: the Pascal-style free-function aliases, `Print (W, 'text')`
beside the screen-wide `Print ('text')`, which work perfectly and were merely
too loud to ship.

The half of the entry about warnings reaching stdout is not fixed and
continues as L-4.

### L-3 — two methods of one name and arity were accepted, and the first silently won

**Fixed in 0.1.4**, verified 2026-09-04.

Refused now, at check time, with the message the situation deserves:

```console
Uncaught: 'Twin' is already defined.
```

Both halves are covered — a duplicated method and a duplicated top-level
function each answer it — where 0.1.3 accepted either in silence and called
the first declaration forever. This is the defect that would have made the
`MoveTo` collision invisible: a pen that quietly moved the viewport instead
of drawing from it.

The harmless case is untouched, as it should be: a method and a top-level
function of one name still coexist, `O.Ping` reaching the method and a bare
`Ping` the function. Inside a class the bare name reaches the *top-level*
one, and `this.Ping` names the method.

---

## Hazards

### H-5 — an installed shim outranks the one beside the program, so `./test.sh` does not test this library's C

**Status:** recorded 2026-12-11 on 0.5.7. A hazard rather than a defect:
**[FUN-017] specifies this order and names this exact consequence.** The
compiler has nothing to fix; the library has to defend itself. ⚠️ **It now
does, and the ask that would have made it unnecessary was declined.**
`finished/PROPOSAL-SHIM-RESOLUTION.md` asked for an environment variable
searched ahead of the installed library; the language cannot read one, which is
a decision recorded in the compiler's own `finished/PROPOSAL-LIBRARY-PATH.md`.
`test.sh` runs the processor from a copy beside the local shims instead —
[FUN-017]'s **first** place, which is the sanctioned mechanism rather than a
dodge, the same document keeping the install's `exec` from `libexec` precisely
*"because that is what keeps `argv[0]` where the search starts from"*.

**Measured.** `libmathffi.so` rebuilt from this repository's own `mathffi.c`
with `alg_libmath_round` returning `999999`, then:

```console
$ ./build.sh && algc --test math.a24
All 78 tests passed.

$ algvm --test math.a24
All 78 tests passed.
```

⚠️ **`Round` was wrong by five orders of magnitude and the 78 tests covering it
passed on both processors.** `build.sh` writes the shims; the tests resolve the
**installed** ones and never reach them. The C half of every unit here is
ungated.

#### What the specification says

[FUN-017]: a library name is searched "beside the **running binary** first,
then in an **installed library** if there is one, then in the **working
directory**, and only then wherever the operating system itself looks." And it
states the pairing outright:

> ⚠️ **The working directory is last of ours rather than second** … the reason
> is that this rule arrived a release after the other: placing it second would
> change which file an existing program opens, where placing it last can only
> turn a failure into a success. A unit taken from the working directory may
> therefore pair with a shim taken from an install — which needs a name
> duplicated in both places to happen at all.

So the ordering is deliberate and the reason is sound. ⚠️ **What triggered it
here was a packaging change, not a code change.** That precondition — "a name
duplicated in both places" — was absent under `algc` until recently: measured
2026-11-12 at 0.3.2, the `algol24` formula shipped **0** shared objects. At
0.5.7 it ships **8**. Nothing in the compiler or this repository changed; a
formula gained eight files and a sound gate became decorative.

#### Nothing redirects it

Tried on 0.5.7 against a working-directory `libmathffi.so` holding a symbol
neither bundle has:

| | |
| --- | --- |
| `DYLD_LIBRARY_PATH="$PWD"` | `No foreign symbol 'alg_libmath_probe' in 'libmathffi.so'.` |
| `DYLD_FALLBACK_LIBRARY_PATH="$PWD"` | the same |
| `ALGOL24_LIB="$PWD"` | the same |
| an **absolute path** in the `in` clause | **resolves** |

The absolute path works and cannot be used: an `in` clause takes a string
literal [FUN-014] and cannot ask what directory it is in, which is the same
wall that put `.so` on every platform and stopped `graph` naming SDL's own
file.

#### CLOSED HERE: `test.sh` runs the processor from a copy

⚠️ **This entry said "there is no library-side fix" and that was wrong.** The
core pointed out the place this document had quoted and not tried: [FUN-017]
searches **beside the running binary** *first*. So putting the binary beside
the local shims is the whole fix.

⚠️ **And the thing on the `PATH` is not the binary.** Homebrew installs a
shell wrapper, which is why a first attempt at this still failed:

```sh
$ cat /opt/homebrew/bin/algc
#!/bin/sh
ALGOL24_LIB="/opt/homebrew/Cellar/algol24/0.5.7/libexec/lib" \
exec "/opt/homebrew/Cellar/algol24/0.5.7/libexec/algc" "$@"
```

Copying *that* copies a script whose `exec` lands back in `libexec`, where
"beside the running binary" is the install again. `test.sh` now reads the
wrapper's `exec` target, copies the **real** executable beside the shims, and
runs the suite through it.

**Measured, with `alg_libmath_round` rebuilt to answer a constant:**

| | `math`'s suite |
| --- | --- |
| `algc` from the `PATH` | **All 78 tests passed** — blind |
| the real binary, copied beside the shims | **6 of 78 failed** — caught |

⚠️ **And a build stamp holds it there.** `build.sh` hashes every shim source
into `ALG_BUILD_STAMP`, compiles it into `libmathffi.so` and writes
`.build-stamp`; `test.sh` asks the resolved library for it through
`alg_libmath_build_stamp` and refuses to run if the answer is not that one. An
installed copy has no such function at all, so the check cannot pass against
one. That is what stops this regressing quietly a second time — a symlink does
not work either, being resolved, which the check would also catch.

**What remains open is the diagnostic, not the gate.** Finding this cost a
deliberate probe, where a word on stderr — when a bare name resolves past a
file of that name sitting beside the program — would make the next discovery
cost one run. ⚠️ **That is NOT on record as asked for, and this entry said it
was.** It cited the compiler project's `PROPOSAL-SHADOWED-LIBRARY.md`, which
was never committed there and no longer exists, tracked or untracked — checked
2026-12-11. It survives only as open question 2 of
`finished/PROPOSAL-SHIM-RESOLUTION.md`, unanswered.

#### A second thing the wrapper does, which bit a test here

⚠️ **The wrapper sets `ALGOL24_LIB`, clobbering what `test.sh` exports.**
Measured: with `ALGOL24_LIB="$PWD"` in the environment, a program run through
the `PATH` `algc` sees `/opt/homebrew/Cellar/algol24/0.5.7/libexec/lib`, and
through the real binary sees the repository.

So `graph`'s `InstallUserFont Falls Back To ALGOL24_LIB` has been writing its
probe font **into the Homebrew Cellar** and erasing it again, on every suite
run since the wrapper appeared. It passed, and the fallback it tests does
work — but it was exercising the install directory rather than this one, and
would fail for an unrelated reason on a root-owned install. Running the real
binary fixes it as a side effect, the export now reaching the program it was
written for.

### H-4 — unbounded recursion ended the process with a signal, and took buffered output with it

**Status:** ⚠️ **ITS STING IS CLOSED in 0.7.1**, verified here 2026-12-13;
recorded 2026-11-12 on 0.3.2 while designing `reflect`. A hazard rather than a
defect: the specification says nothing about stack exhaustion, and a language
that keeps live state on the C stack in two of its three processors has nothing
obvious to promise instead. The library defends itself.

**Both halves of the sting are gone, and each was measured here rather than
taken on report.**

A runaway recursion now **flushes what the program had written** and reports
the same sentence with the same status on all three processors, where it used
to die on a signal and take the buffered output with it:

```console
$ algc so.a24 ; echo "exit $?"
this line is buffered before the overflow
Uncaught: The call stack overflowed.
exit 70
```

`algvm` adds `at so.a24:5` and is otherwise identical; the compiled binary
matches the interpreter exactly. ⚠️ **Exit 70 and that sentence are the
machine's own**, adopted by the other two so a runaway recursion fails alike
everywhere.

And a coroutine now gets **as much stack as the main execution**, so the figure
this entry recorded — 119 frames inside a coroutine against the main
program's 964 — no longer describes anything. Swept interpreted, both bodies
recursing to a fixed depth:

| depth | main | inside a coroutine |
| --- | --- | --- |
| 100, 200, 500, 900 | ok | ok |
| 1500, 3000 | overflows | overflows |

⚠️ **The PROPERTY is portable where the figure is not.** Each platform matches
its own main thread, so the number still depends on `ulimit -s` and the
architecture — what is now guaranteed is that a thread body may recurse as
deeply as the program that started it, which is the part a library can design
against. This is what the ≈1 MB-against-8 measurement in this entry was really
complaining about.

⚠️ **WHAT REMAINS, AND IT IS WHY `reflect`'s CYCLE GUARD IS UNTOUCHED.** An
overflow is still **fatal and uncatchable** — a `try` around the recursion does
not see it:

```console
$ algc h4.a24
Uncaught: The call stack overflowed.
```

So a describer walking a cyclic graph still ends the process; it now ends it
legibly instead of with SIGSEGV and an empty stdout. The five tests that pin
the guard stay exactly as they are, and `Describe` is still wrong without it.

**Why it is recorded now.** Before reflection a generic walk over somebody
else's data could not be written at all, so this was only reachable by writing
an obviously non-terminating function. `Fields` and `Member` make a generic
recursive walk four lines long, and a cyclic object graph is ordinary data —
a parent pointer, a doubly linked list, two nodes that know each other. So the
hazard went from theoretical to the first thing a describer meets.

⚠️ **IT CHANGES SHAPE INSIDE A COROUTINE, AND STAYS A HAZARD.** Coroutines
are stackful [`NOTES-THREADS.md`], so a recursive walk inside one exhausts
**that coroutine's** stack rather than the process's. The core measured a
deliberate 100,000-frame recursion inside one on AArch64: it **faults on the
guard page** under the coroutine's stack rather than writing into whatever
lies below, dying with **SIGBUS, exit 138**. ⚠️ **That is better containment
and not a fix** — the process still ends on a signal, so this entry's real
sting is untouched: buffered output is still lost, and a describer still needs
its cycle guard. ⚠️ **The core had predicted 139 and measured 138**, which is
the reason to run it rather than reason about it.

That is the core's measurement on its own machine, reported 2026-12-12, and it
is **AArch64 only** — see `NOTES-THREADS.md` for what that limit means for
`threads.a24` on other architectures.

#### The depths, measured here on 0.7.0

⚠️ **THIS REPOSITORY HAS NOW RUN IT, AND THE NUMBER IS THE SURPRISE.** The
core measured *that* an overflow faults on the guard page; what nobody had
measured is **how deep a coroutine's stack actually is**, which is the figure
a consumer needs. Binary search for the deepest surviving call depth of a
plain recursive procedure, 2026-12-13 on macOS/arm64, each depth in its own
process:

| | the main program | inside a coroutine |
| --- | --- | --- |
| `algc` interpreted | 964, then SIGSEGV | **119**, then SIGBUS |
| `algvm` | 4096, then a clean `rc=70` error | 4095, then a clean `rc=70` error |
| compiled C | beyond 40000, not reached | 9356, then SIGBUS |

⚠️ **A COROUTINE IS NOT A WORSE PLACE TO RECURSE; IT IS A ONE-MEGABYTE PLACE
TO RECURSE.** This entry claimed the asymmetry was coroutine-specific, which it
is not — corrected 2026-12-13 after the core named the cause, and then checked
here rather than taken on trust. Sweeping `ulimit -s` and re-running both
positions:

| process stack | main depth | coroutine depth |
| --- | --- | --- |
| 8176 KB (this machine's default) | 964 | 119 |
| 4096 KB | 481 | 119 |
| 2048 KB | 239 | 119 |
| 1024 KB | **118** | 119 |

The main stack's depth is **perfectly linear** in the limit, and the
coroutine's is **invariant** under it — its stack is allocated independently
rather than carved from the process's. At a 1 MB process stack the main program
reaches 118 and a coroutine 119, so **the per-frame cost is the same wherever
the recursion runs**: about 8.5 KB of C stack per interpreted guest frame. The
8× is nothing but 8176 KB against a coroutine's ≈1 MB, which is a **chosen
constant** in the runtime and not a fault. Raising it is bounded by Windows
committing each stack where POSIX leaves it lazy, so it is a trade rather than
an oversight.

⚠️ **The consumer-side conclusion survives the correction intact**, which is
why the numbers are still here: a recursive descent that is safe in a program
today has **eight times less room** the moment the same code is moved inside a
`Coroutine`, and that move is exactly what level 1 asks for. `prism`'s mesher
is a deep call tree. What changed is the explanation, not the constraint —
`threads.a24` must not recurse per thread, and a consumer whose thread body is
a deep tree needs the 119.

⚠️ **AND THE ALREADY-PRINTED OUTPUT IS LOST, WHICH IS THIS ENTRY'S REAL STING
AND THE ONE GENUINELY NEW FINDING.** The depth above turned out to be a
constant; this does not. The core had the main-stack signal death on record and
had not connected it to the buffer, and it makes **every** signal death in the
tree walker look like a program that never started. A 400-frame recursion inside a coroutine,
interpreted, after a `WriteLn` that had already completed:

```console
$ algc deep.a24 ; echo "rc=$?"
rc=138
```

**No output at all** — not the line printed before the coroutine was even
created. `algvm` and the compiled binary both run the same program to
completion and print both lines, so a program can be developed interpreted,
die silently, and work when compiled.

⚠️ **`algvm` is the one that fails WELL, and it is worth saying so.** It
refuses at 4096 frames with an ordinary error and a non-signal exit, in both
positions, so the bytecode machine is the only processor of the three where
stack exhaustion is a diagnosable event rather than a dead process. Whatever
the other two end up doing, that is the behaviour to point at.

**Measured.** Two instances pointing at each other, walked by the obvious
recursive describer:

```algol24
var A := Node ('a');
var B := Node ('b');
A.Peer := B;
B.Peer := A;

function Naive (X : Any) : String;
begin
    if X = nil then Exit 'nil';

    var Out := TypeOf (X).Name + '(';
    for var F in Fields (X) do Out := Out + F + '=' + Naive (Member (X, F)) + ' ';
    Exit Out + ')';
end
```

```console
$ algc cycle.a24 ; echo "exit: $?"
exit: 139
```

⚠️ **Exit 139 is SIGSEGV, and stdout came back EMPTY.** Three `WriteLn` calls
ran to completion before the recursion started and **none of their output
appeared** — the buffer died with the process. Nothing on stderr either. That
is the sharp part: not that infinite recursion fails, which is unremarkable,
but that it fails with no diagnostic and destroys the record of how far the
program got. A `try … except` cannot catch it, so a library cannot turn it into
a raised error.

#### How the library defends against it

`reflect` carries the set of containers it has already entered, and both its
routines stop on arriving somewhere twice. Instances and collections are
identity-comparable and usable as `Set` members, deduping by identity, which is
what makes the guard cheap and exact:

```console
cycle-safe:  Node(Tag='a' Peer=Node(Tag='b' Peer=<Node seen>))
self-ref:    Node(Tag='s' Peer=<Node seen>)
```

⚠️ **Any future generic walk here needs the same guard, and no test will tell
you it is missing.** Every natural fixture is acyclic, so an unguarded walker
passes its whole suite and takes down the first consumer that owns a back
pointer. `reflect`'s `Describe Terminates On A Cycle`,
`Describe Terminates On A Self Reference`,
`Describe Terminates On A Collection Holding Itself`,
`SameContent Terminates On Two Cycles Of The Same Shape` and
`SameContent Terminates On A Self Reference` exist to keep that from rotting.

### H-3 — `and` and `or` look like bitwise operators and are not

**Status:** **mostly closed by 0.1.6**, which added `&`, `|`, `^`, `~`, `<<`
and `>>` [EXP-023, EXP-024] and a warning when `and` or `or` is handed an
Integer. Recorded 2026-10-24 as a hazard; what remains is narrow and is
described at the foot of this entry. Specified by [EXP-010], checked before
being written up.

The hazard as recorded, which 0.1.5 and earlier had in full: the language had
**no bitwise operations of any kind**, and the two operators
that look like they would do the job quietly do something else. `and` and `or`
test truthiness and yield an *operand* rather than a Boolean, so the obvious
thing a reader writes compiles and answers a plausible wrong number:

```algol24
WriteLn (6 and 3);     // 3   -- bitwise would be 2
WriteLn (6 or 3);      // 6   -- bitwise would be 7
```

Nothing is wrong here. [EXP-010] says both operators test truthiness, and
`conformance/0048-logical-operators.a24` asserts the operand-yielding result in
terms. The hazard is that the *absence* of bitwise operators is concealed by the
presence of two operators wearing their names — so the failure is a wrong number
rather than `Undefined`.

**And on 0.1.5 every other spelling was absent**, which is what made the trap
worth recording rather than merely noting:

| Written | Result |
| --- | --- |
| `6 & 3`, `6 \| 3`, `6 ^ 3`, `~0` | `Error: Unexpected character` — not lexed |
| `1 << 4`, `256 >> 4` | `Expect expression!` |
| `6 xor 3`, `6 band 3`, `6 bitxor 3` | parse errors |
| `Xor (6, 3)`, `Shl (1, 4)` | `Undefined variable` |

The word "bitwise" did not appear in the specification.

#### What 0.1.6 changed, measured

`finished/PROPOSAL-BITWISE-OPERATORS.md` was accepted. Verified on 0.1.6:

| Written | Answers |
| --- | --- |
| `6 & 3`, `6 \| 3`, `6 ^ 3`, `~6` | `2`, `7`, `5`, `-7` |
| `1 << 4`, `256 >> 4` | `16`, `16` |
| `1 << 70` | `1180591620717411303424` — grows rather than wrapping [EXP-007] |
| `-7 >> 1` | `-4`, the floor — the shift is **arithmetic** |
| `-7 div 2` | `-3`, truncated toward zero, so a shift is not a division |
| `1.5 & 2`, `True & True`, `~1.5` | refused: `& expects Integers.` |
| `6 and 3` | still `3`, and now **warns** and names `&`, `\|` and `~` |

⚠️ **The remaining hazard is the warning's stream, not the arithmetic.** The
new warning is written to **stdout**, so a unit using `and` on an Integer would
add a line to every consumer's output. That is L-4, not a separate fault.
Measured: no unit in this library triggers it, because this entry already had
them avoiding the construct.

⚠️ **A right shift is still not a division**, which is the one trap that
survives. The old note that `div` truncates where a shift floors now matters
*more* rather than less, because both spellings are available and they disagree
on exactly the negative values where it is easy not to look.

#### How the library defended against it before 0.1.6, none of which remains

1. **Reach for C, and say so.** `graph` declares
   `XorWords … external 'alg_xor'` with a doc block naming the gap. That is the
   right shape for a gap the language does not offer — an `external`, without
   ceremony.
2. **Know that the C answer is narrow.** `alg_xor` is
   `(int64_t)(int32_t)((uint32_t) a ^ (uint32_t) b)` — a **32-bit** operation
   declared as `(Integer, Integer) : Integer`. Correct for a pixel word, wrong
   for an Integer, and the declaration cannot say which. Deliberate narrowing
   rather than H-1's accident, but it means the helper must stay private to the
   unit that needs that width.
3. **Do not write a general `bits` unit.** A pure Algol-24 exclusive or is
   writable and costs 0.7 ms per call — 13.94 s for 20,000 of them, measured —
   so it would be unusable in the pixel loop that wants it most, and a
   foreign one would carry `alg_xor`'s width problem into a public surface.
4. **Arithmetic, where the quantity is small.** `crt`'s `ByteAt` picks a byte
   with `div` and `mod`, and both units split colors into channels the same
   way. Correct, slow, and duplicated — which is the cost this hazard actually
   imposed.

#### What has been removed since

**Defences 1, 2 and 3 are gone**, `alg_xor` with them. The measurement that
decided it, three runs, bare loop subtracted:

| | per call |
| --- | --- |
| `alg_xor`, the foreign call | 7.58 µs |
| native `^` | **1.87 µs** |
| the hand-rolled `div`/`mod` version | 547 µs |

So the C was not a necessary evil but **four times slower** than the operator
that replaced it — a foreign call's overhead dwarfing a one-instruction
operation. Note 3's warning against a pure Algol-24 exclusive or was right
about the hand-rolled loop and says nothing about a native operator.

It also fixed a fault. `alg_xor` narrowed to 32 bits and sign-extended, so an
impossible color silently drew a wrong pixel under `XorPut` where `CopyPut`
already raised — `Buffer.PutInt` refusing anything outside int32. Measured
before the change:

```console
CopyPut with a huge color:
  raised: Integer 4278190079 is too large to use here.
XorPut with the same color:
  drew without complaint
```

`SetColor` is now bounded at `White + Blink`, so such a color is refused at
the call rather than deep in a draw, and the two write modes agree.

**Defence 4 is gone too**, and with it the last of this entry's cost. `crt`'s
`ByteAt` is one line:

```algol24
Exit (B.GetInt ((N div 4) * 4) >> (8 * (N mod 4))) & 255;
```

where it used to add 2^32 to bring a negative word into range, then build a
multiplier in a loop and divide by it — because `div` truncates toward zero
and so is not a shift. **The mask makes the correction unnecessary**: `& 255`
discards the sign-extended bits, so no `+ 4294967296` survives anywhere in
either unit.

Seven sites in all: `ByteAt`, `graph`'s `Mix`, its RRGGBBAA pixel path, its
font colour probe, and `HighVideo`/`LowVideo` in both units.

⚠️ **Equivalence was proven before any of it was changed**, not after. The old
and new forms were run against each other over the int32 range — all four byte
positions for `ByteAt`, every colour a bounded setter now admits for the
channel split, and the signed pixel words including `-2147483648` — at zero
disagreements. Then the tests: each converted path has a named one, the
RRGGBBAA path being covered by `An Emoji Glyph Arrives In Its Own Colors`
rather than by the formula alone.

**This one has a proposal rather than only a defence.**
`finished/PROPOSAL-BITWISE-OPERATORS.md` asks the language project for the six
operations over the unbounded Integer, where they can be total in a way no
library can manage: infinite two's complement needs no width, so `not 0` is
`-1` and `1 shl 70` grows by [EXP-007] rather than wrapping.

### H-2 — a String returned from C borrows the bytes, and does not copy them

**Status:** hazard, not a defect. Recorded 2026-09-05 while building `file`.
The library's defence is below; whether the language wants to say anything
about it is the compiler project's call.

**Still present on 0.2.4**, re-verified rather than assumed: a C function that
reuses one static buffer was declared to answer a String, called twice, and the
String held from the first call changed under the second —

```console
held: alpha
after a second call, the first String is: omega
```

— so the buffer-and-count discipline this library keeps is still load-bearing
and not a precaution against something since fixed.

A foreign function declared to answer a `String` hands back a `const char *`,
and the String that arrives **points at the C's own memory**. It is not a
copy. So a C function that reuses or frees its buffer corrupts a String the
program is still holding — silently, with no error, and at a distance:

```algol24
function ReadAll (Path : String) : String;
    external 'alg_file_readall' in 'libfileffi.so';

var A := ReadAll ('a.txt');
var B := ReadAll ('b.txt');     // the C reused its buffer

WriteLn (A);                     // garbage: A pointed at what B overwrote
```

Measured, not assumed. `A` came back as `first file` before the second call
and as binary rubbish after it, with `A = 'first file' + #10` answering False.

This is arguably the same ground [FUN-014] already covers — the language
defines the call and not the callee, and a C function's memory is the callee's
business. It is recorded separately because the failure is *not* a signature
mismatch: the declaration is right, the types agree, and the call is
well-formed. What is wrong is a lifetime, which nothing in the declaration can
express.

**The library's defence: no foreign function here answers a pointer.**

`fileffi.c` says so at the top and every function obeys it. A read fills a
buffer the *caller* owns and answers a count:

```algol24
var N := RawSize (Path);
var B := Buffer (N);            // sized exactly -- see below

RawRead (Path, B.Address, N);

Exit B.Text;
```

Going the other way is safe and needs no care: a `String` passed **into** C
arrives as bytes the C reads during the call and does not keep.

**A neighboring trap, found the same day.** The library's C is named
`alg_something`, which is also the compiler runtime's prefix. `fileffi.c`
first used `alg_file_exists` -- a name the runtime already defines. Nothing
failed while the C was a shared library, because the interpreter resolves the
library's copy first; it failed only when `examples/build.sh --static` linked
everything into one executable. Not a language fault, but worth knowing that
the two namespaces overlap and only one build shows it.

**A Buffer must be sized exactly, which helps.** `Buffer.Text` refuses a
buffer holding a zero byte — `A Buffer holding a zero byte has no Text.` — so
a buffer larger than its contents fails on its own trailing zeros rather than
answering a truncated String. That turns a silent fault into a loud one, and
is why `file` calls `alg_file_size` before every read.

### H-1 — a foreign declaration's signature is never checked, and a mismatch is silent

**Status:** specified behavior, not a defect. Recorded 2026-09-02,
reclassified the same day on reading [FUN-014], and deliberately left alone
in 0.1.4 — there is nothing here for the compiler to fix, and the library's
defences below are the answer.

This was first written up here as a defect. It is not one, and the specification
says so in terms:

> **THE LANGUAGE DEFINES THE CALL AND NOT THE CALLEE** […] What a foreign
> function does, whether the symbol exists, and whether the declared types match
> the C ones are all outside this specification and cannot be checked by it. A
> declaration that misdescribes a C signature is undefined behavior in the
> ordinary C sense — the conformance corpus tests that a call is *made*, never
> what it reaches.

So there is nothing for the compiler project to fix. It is kept here because the
library reaches for `external` whenever the language runs out, which makes this
the sharpest edge the library routinely stands next to.

**The symbol's existence *is* checked**, and is the only thing that is:

```algol24
function Nope (X : Double) : Double; external 'no_such_function_anywhere';
```
```console
Uncaught: No foreign symbol 'no_such_function_anywhere'.
```

**Every other mismatch is silent.** Measured on macOS/arm64 with `algc 0.1.3`:

| Declared | Reality | Result |
| --- | --- | --- |
| `trunc` as `: Integer` | returns `double` | `0` for every input |
| `strlen` as `: Double` | returns an integer | `7.951317102442115E-275` |
| `sqrt` as `(X : Integer)` | takes `double` | `0.0` where `3.0` was right |
| `atan2` with one argument | takes two | `atan2(x, whatever was in the register)` |

The `strlen` value is not the answer in the wrong register — its bit pattern is
`0x070605ffffffffff`, which is uninitialized memory.

**The wrong value is deterministic**, which is what makes it dangerous rather
than merely wrong. Five runs gave the identical result, so a test asserting it
would pass and keep passing. It is deterministic without being stable — it
tracks the argument in ways unrelated to the function:

```
StrLenD ('a')                         ->  7.94992889512769E-275
StrLenD ('hello')                     ->  7.951317102442115E-275
StrLenD ('hello world, a longer one') ->  7.94992889512769E-275
```

**The two processors disagree.** The same program answers
`7.951317102442115E-275` interpreted and `NaN` compiled. Both are garbage and
neither back end is wrong to produce its own, so this sits below where the
conformance corpus can see — consistent with [FUN-014] rather than a violation
of it.

**Reading cannot catch it.** `function Trunc (X : Double) : Integer; external
'trunc';` looks entirely reasonable — it is what a Pascal programmer would
write, and `Trunc` is *supposed* to answer an Integer. Only libm's actual
prototype says otherwise.

#### How the library defends against it

1. **Every `external` gets a test asserting a known value**, never merely that
   the call returns. `Sqrt (9.0) = 3.0`, not "`Sqrt` returned something".
2. **Where no C function has the wanted signature, write one.** `Trunc` is the
   worked case: libm's `trunc` returns a `double` and there is no `lltrunc`, so
   `mathffi.c` supplies `alg_trunc` returning an `int64_t`. Bending the
   declaration to fit an existing symbol is what this hazard punishes; writing
   the symbol is what avoids it.
3. **Keep the logic in Algol-24 and the C minimal.** `Trunc`'s domain checks are
   in `math.a24`, where they are readable and tested, and `alg_trunc` is four
   lines.
