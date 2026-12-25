# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

The **runtime library for Algol-24**, written in Algol-24.

⚠️ **This project is a *user* of the language, not part of it.** The compiler
lives in a separate repository and is deliberately not vendored here. `algc` is a
tool on `PATH` (`brew install algol24`) and is treated as one: do not build it,
do not read its sources to work out how something behaves, and do not run its
harnesses. Pulling a copy of the specification to work from is fine — the spec is
reference material, the implementation is not.

⚠️ **Turbo Pascal is an homage, not a compatibility target.** Its routine names
and its reference's shape are borrowed deliberately, but "Turbo Pascal did it
this way" is never on its own a reason. Where a better answer exists, take it
and document why — and in particular **do not inherit Pascal's limitations**,
which answered to a 16-bit machine with a bounded `LongInt`. `Trunc` answering
an exact Integer for any finite Double, rather than refusing past 2^63, is the
worked example.

⚠️ **When the Pascal justification is removed, re-derive rather than reverse.**
`Round`'s ties-to-even survived losing its "Turbo Pascal does it" reason,
because the real reasons — IEEE 754 consistency and freedom from bias — were
better ones. Changing code to look responsive is the wrong move.

⚠️ **Do not describe Algol-24 as "Pascal-flavored".** That sells it as a
derivative of an old thing, when the old-looking surface is the deliberate part
and the capability behind it is the point. Pascal may be named as the *syntax's*
lineage, never as the language's identity.

## How work proceeds

**The user names the unit, and the methods within it.** Do not choose the next
unit, expand a unit's surface beyond the methods named, or derive scope from any
document — including anything found in the compiler repository. Wait to be told.

Each assignment carries the same standing expectations, which do not need to be
restated:

- **Full unit test coverage** of the methods named — per method, not per unit.
- **A `REFERENCE.md` entry** for each method. See below.
- **Algol-24 wherever the language allows it.** Reach for `external` only where
  the language genuinely cannot express the thing, never because a foreign call
  would be shorter.
- **C may be written here** to back an `external` declaration. That is
  application code this repository owns, and is not the same as building the
  compiler.

### Gaps and defects are not the same thing

| | What it is | What to do |
| --- | --- | --- |
| **Gap** | the language does not offer it | write an `external` and carry on |
| **Defect** | the language behaves *wrongly* | stop, record it in `DEFECTS.md`, tell the user |
| **Hazard** | the language behaves *as specified*, sharply | record it in `DEFECTS.md`; the library defends itself, the compiler has nothing to fix |

⚠️ **Check the specification before calling something a defect.** The first
finding here was written up as one and turned out to be specified behavior —
[FUN-014] says a mismatched foreign signature is undefined behavior and outside
the specification. It is now hazard H-1.

⚠️ **Verify a fix before closing it, and check what it did NOT change.**
0.1.4 closed L-2 and L-3; confirming it meant re-running the reproductions,
checking the narrow fix was narrow (an ambiguous overload must still warn),
and running the whole suite against the new compiler. One half of L-2 was
untouched and continues as L-4.

### ⚠️ A green result is not evidence until it has been seen red

The rule behind most of what this repository has got right, and behind both
times it was fooled. A check that cannot fail reads exactly like a check that
passes, in every report either produces.

Paid for here twice:

- **H-5.** `./test.sh` reported **All 78 tests passed** for `math` while
  `alg_libmath_round` answered `999999`, because it resolved the installed shim
  and never ran the C `build.sh` had just written. Seen red only by rebuilding
  a shim wrong on purpose — after which 6 of 78 failed, which is what proved
  the gate. The build stamp exists to keep it red-able.
- **The `file` fixtures.** Six directory tests cleaned up on their last line,
  so a failed assertion left the fixture and poisoned every later run — ten
  `MkDir` failures from five directories an interrupted run left behind, and
  git cannot see an empty directory, so `git status` was clean throughout. The
  `finally` was trusted only after one assertion was broken in place and the
  fixture was still removed.

**So: break it on purpose before believing it.** A new gate, a new fixture and
a repaired test each owe one deliberate failure, and a green suite that has
never been seen to fail is a claim rather than a measurement.

⚠️ **AND AN ARGUMENT THAT ELIMINATES ONE EXPLANATION HAS NOT ESTABLISHED THE
NEXT ONE.** The sharpest reasoning this repository produced in 2026 was also
wrong, and `DEFECTS.md` L-11 is the case. A fault that failed when the VM
collected at *every* safe point and passed when it collected *never* does prove
the collection **rate** innocent and a **reachability** fault guilty — both
projects agreed, and the inference was sound. The conclusion drawn from it, that
the **marker** was at fault, was never argued: it was assumed, because a marker
was the only mechanism either project had in view. The real cause was a raw
pointer compared by identity, which no marking check can see and which
`ALG_POISON=1` hid perfectly, a withheld body being unable to impersonate
anything. ⚠️ **So name the step from "not X" to "therefore Y" and ask what else
is in the gap**, especially when the argument feels like the best one available
— that feeling is what stopped either project looking.

⚠️ **AND A RED RESULT NEEDS READING, NOT COUNTING — the rule has a mirror and
this repository found it the hard way on 2026-12-13.** One row of `DEFECTS.md`
L-11's perturbation table recorded a shape failing **40 of 40** under `algvm`.
It was a **syntax error** in all forty runs, on all three processors: the shape
was written `private Dead : Integer := 0;` where `private var Dead …` is the
spelling, and the counting loop scored a run as failed whenever its output held
no `All 33 tests passed` line, without ever reading what the output *did* hold.
A wrong reason for the expected answer passes a count exactly the way a right
one does. ⚠️ **So a fixture that is supposed to fail owes the same admission
gate as one that is supposed to pass**: every shape in that table is now put
through the interpreter first and admitted only on a clean pass, so that a red
under the processor being measured is known to be the red in question. The
general form: **a measurement of a failure is only as good as the instrument's
account of what failed.**

⚠️ **The sharp corollary is about RECORDED output.** `REFERENCE.md`'s
examples and any `.expected` file are written from what actually printed, which
is right for avoiding a typo and worthless for checking a claim — and nothing
in that instruction says which of the two you are doing. **A recorded output is
evidence of agreement, never of correctness.** What makes one a check is that
whoever recorded it knew the right answer independently.

⚠️ **And the worst case is an answer that is PRESENT BUT UNREAD.** The
compiler project found eleven fixtures contradicting the rule they sat under in
the same file — both halves machine-readable, neither ever compared, for years
(`DEFECTS.md` L-8). The same shape is here: `check-reference.py` skips every
```algol24``` block not followed by a ```console``` one, so **the documented
signatures in `REFERENCE.md` are read by no check at all**, while the real ones
sit in the `.a24` files beside them. Measured 2026-12-12 — 171 Declaration
excerpts, 194 signatures with parameters, 0 documented parameter names missing
from the units — so it has not bitten, but that check was coarse and would
miss two routines' parameters transposed.

⚠️ **Never fix a defect, never work around one silently, and never open the
compiler to diagnose one.** The user creates the defect in the compiler project
and fixes it there. `DEFECTS.md` is the list.

⚠️ **If you find yourself needing to build the language, something has gone
wrong with the arrangement.** Say so rather than pushing through.

## Commands

```sh
./test.sh                 # everything: units, reference examples, the example app
./test.sh math.a24        # one unit

./build.sh                # the library's own C -> lib*ffi.so
./check-reference.py      # run every REFERENCE.md example, diff against its output
./carriers.sh             # threads compiled, with and without carriers; TSAN=1 for races
examples/build.sh         # the example app; --static for a self-contained binary
examples/check.sh         # the app must agree interpreted and both ways compiled

algc --test math.a24      # one unit directly, with the full report
algc math.a24             # run a program
```

⚠️ **Run from the repository root.** `uses` resolves beside the importing file
and then the working directory, and `external … in 'libmathffi.so'` is found
the same way.

⚠️ **THE SHIM HALF OF THAT NEEDS COMPILER 0.4.1, and on Linux it is the whole
suite rather than a detail.** A unit was found in the working directory and its
shim was not: macOS and Windows hid it, their loaders searching the current
directory themselves, where Linux's does not. So every unit that calls into C
failed at its first test — `crt` all 35 of them — with
`Cannot open foreign library 'libcrtffi.so'`. Against an older compiler the
way through is `LD_LIBRARY_PATH="$PWD"`; against 0.4.1 there is nothing to set.

⚠️ **AND A BARE-NAMED `external` NEEDED THE SAME RELEASE.** `math` declares
`external 'atan'` with no `in` clause, which resolves from the running program
— libSystem on macOS, and on Linux a libm the compiler had no reference to, so
`--as-needed` dropped it and all 78 of `math`'s tests answered
`No foreign symbol 'atan'.` Fixed in the compiler, not here; what this
repository owes it is the `-lm` on its own link lines, which `build.sh` and
`examples/build.sh` now carry.

Unit tests are the whole of the testing story. Conformance cases, refusals and
interpreted-versus-compiled comparison belong to the compiler project.

⚠️ **There is no per-test filter, and no per-file one either.** `--test X.a24`
runs every test block reachable from `X.a24`, its imports included. The narrowest
thing that can be run is a leaf unit.

## Writing a unit

Units are flat in the repository root, so `uses math;` resolves for a consumer in
a sibling directory or the working directory. Unit names are lowercase.

The house style, which `../algol24.com/gen/Strings.a24` models well:

- A `///` doc block above the `unit Name;` header, which comes **before** any
  `uses` clause, and above every declaration.
- The summary is one sentence ending in a full stop, no longer than a second
  line, saying something the signature does not.
- Sections in order: `# Raises`, `# Safety`, `# Examples`, `# Satisfies`,
  `# Since`. `# Examples` **cites a test by name** rather than carrying a
  fragment.
- ⚠️ **No `⚠️` in a doc comment.** It reads as a hazard needing action, where
  what is being recorded is settled knowledge. State the constraint in the
  paragraph's first sentence instead. The convention belongs in files like this
  one.
- Tests inline at the foot of the unit — `test 'Name'; begin … end`, using
  `AssertEqual`, `AssertTrue` and `Fail`, plus `AssertNear` from `testing`.
- ⚠️ **Assert Doubles exactly where IEEE 754 guarantees it, and to a tolerance
  where it does not.** The arithmetic operations and `Sqrt` are required to be
  correctly rounded, so `AssertEqual (3.0, Sqrt (9.0))` holds on any conforming
  platform. Nothing is required of `Sin`, `Cos`, `Exp`, `Ln` or `ArcTan`, whose
  last bit may differ between one libm and another — those get `AssertNear`.
  Using a tolerance where exactness holds only weakens the test.
- ⚠️ **`graph` shadows `Write` and `WriteLn`, so a graph program reports to
  the console through `System.Write` and `System.WriteLn`.** The built-ins
  stay reachable under their own unit's name, variadic and untouched, and
  every `graph` example in `REFERENCE.md` uses them. Getting this backwards
  is easy: a bulk rename that qualifies a *grid* write sends window text to
  the console, which `check-reference.py` catches only because the example
  then prints the wrong thing.
- ⚠️ **`Fail` and the assertions exist only under `--test`.** A helper that
  calls `Fail` answers `Undefined variable 'Fail'.` in an ordinary program, so a
  `REFERENCE.md` example for one has to be a `test` block.

## Writing C for a unit

⚠️ **A foreign declaration must name a C function whose *real* signature is the
one wanted.** Nothing checks this — [FUN-014] says a mismatch is undefined
behavior and outside the specification — so the failure is a plausible wrong
number, not an error. See `DEFECTS.md` H-1.

⚠️ **When no C function has the wanted signature, write one.** Do not bend the
declaration to fit what libm happens to offer. `Trunc` is the worked case: libm's
`trunc` returns a `double` and there is no `lltrunc`, so `mathffi.c` supplies
`alg_trunc` returning an `int64_t`.

- C sources are named `<unit>ffi.c` and build to `lib<unit>ffi.so` — **`.so`
  on every platform, macOS included** — and `./build.sh` picks up `./*ffi.c`
  automatically.
- Reach them with `external 'alg_thing' in 'libmathffi.so'`. Without the
  `in` clause the symbol is looked for in the running program, which is `algc`
  itself and will not contain ours.
- ⚠️ **`.so` everywhere is deliberate, and it is what makes the units
  portable in place.** `dlopen` reads a file's contents and not its extension
  — measured: a Mach-O built with `-dynamiclib` and named `libprobeffi.so`
  loads on macOS and its symbol resolves. Since an `in` clause takes a string
  literal and cannot ask what host it is on, a `.dylib` spelling would have
  forced every source to be rewritten per platform, the way
  `shroom-slots` rewrites its own. One spelling serves macOS, Linux and the
  BSDs instead. Only `build.sh`'s *flag* differs — `-dynamiclib` against
  `-shared -fPIC` — so `file lib*.so` says Mach-O here and ELF on Linux.
- ⚠️ **The name must still be the full file name.** `in 'libmathffi'` does
  **not** resolve.
- ⚠️ **A SHIM THAT CALLS A RUNTIME SYMBOL NEEDS `-undefined dynamic_lookup` ON
  macOS, AND `build.sh` HAS NEVER PASSED IT.** All eight shims here call libc or
  SDL and nothing else, so the question had not come up; the first one to call
  into the processor — `alg_carrier_enter` and its companions — fails at link
  with `ld: Undefined symbols: _alg_carrier_enter`. The symbol is resolved at
  `dlopen` time out of the running program, which is the arrangement the `-lm`
  note below describes, but Mach-O will not *link* a dylib that leaves one
  undefined without being told to. ELF's default is already this, so it bites
  macOS only — loudly, at build time, which is the good kind. Measured
  2026-12-14 on 0.7.7. ⚠️ **The core's build line is incomplete for this**:
  `-DALG_CARRIERS -lpthread` is what a *program* wanting carriers adds, and a
  *shim* wanting them needs this flag as well, at a different build step.
  ⚠️ **AND THE FLAG BUYS THE LINK BY SELLING THE DIAGNOSTIC.** With it, a
  **mis-named** runtime symbol no longer fails at load either: it fails at the
  **call**, with `dyld: missing symbol called` on stderr, **exit 134**
  (SIGABRT), the symbol not named in the program's terms, and **stdout empty**,
  the `WriteLn` before the call dying buffered — so the program looks like it
  never started. That is strictly worse than a mis-named *shim* symbol, which
  the FFI reports properly as `No foreign symbol`. What catches it is this
  file's own rule that every `external` gets a test asserting a known value:
  such a test aborts rather than failing, and the suite reads an abort as red.
- ⚠️ **AND THE FIVE SHIMS THAT DECLARE BLOCKING DO NOT USE THAT FLAG — THEY
  PROBE, WHICH IS THE HOUSE PATTERN NOW.** `crtffi.c`, `dosffi.c`, `fileffi.c`,
  `graphffi.c` and `threadsffi.c` each carry a private `alg_blocking` that
  resolves `alg_carrier_blocking` with `dlsym (RTLD_DEFAULT, …)` —
  `GetProcAddress (GetModuleHandleA (NULL), …)` on Windows — caches it, and
  no-ops when it is absent. A copy per file rather than a shared header, the
  same call this file makes about `crt` duplicating `graph`'s constants.
  ⚠️ **The point of probing is the FLOOR**: four of those five sit at 0.1.6 or
  0.6.0, and an undefined `_alg_carrier_blocking` would stop them loading
  against every release older than the primitive — a floor paid so that a
  terminal program that beeps can declare a nap it will never make from a
  carrier, which fails this file's own consumer-visible-benefit test. Two
  things fall out: a probed symbol is **not** an undefined one, so those five
  need no `-undefined dynamic_lookup` and cannot acquire the mid-run abort
  above; and `dlsym` is never undefined in practice however it is linked,
  because whatever loaded the shim did so with `dlopen`.
  ⚠️ **AND THE PRIMITIVE THEY PROBE HAD A LEAVE-SIDE DEADLOCK FROM THE DAY IT
  WAS WRITTEN, WHICH IS A FLOOR AND NOT A FOOTNOTE.** Leaving a span
  decremented the blocking count and then waited without counting itself as
  parked, so a collector already waiting on `parked + blocking` waited for a
  thread waiting for it. Fixed in the core on 2026-12-14 and **not in 0.7.7**.
  It is latent here only because this library has one carrier and never starts
  a second, so no concurrent collector exists to wait — the same ground the
  commit that added the thirteen declarations stood on when it claimed
  inertness. **The release carrying that fix is therefore a floor for anything
  this library runs on a second carrier**, and the thirteen wrappers become
  load-bearing and hazardous on the same day. None of the thirteen can nest
  inside the runtime's own eleven declared spans, every one being pure C
  between its enter and its leave with no call back into the runtime.
  ⚠️ **ONE variable carries the whole handshake and is never left NULL once
  resolved.** A reader sees either NULL, and probes again harmlessly, or a
  pointer it can call. A separate "have we looked yet" flag would need ordering
  between two writes, and a reader seeing the flag before the pointer would
  skip the declaration and **hang** — the one failure the code exists to
  prevent, reintroduced by the bookkeeping meant to make it cheap.
  ⚠️ **A GREEN HERE IS UNREADABLE WITHOUT A REPORTER.** A shim that resolved
  the primitive and a shim that silently took the no-op path both nap and both
  answer correctly, so "it worked" does not say which ran. The scratch control
  carries a function answering which branch the probe took, and reads `-1`
  before any call, `1` where the symbol is there and `0` where it is not, on
  both processors. Without it the check proves only that nothing crashed.
- ⚠️ **THE AUDIT OF BLOCKING CALLS MUST READ THE PLATFORM BRANCHES, NOT GREP
  FOR THE POSIX NAMES.** The first pass here found nine calls and the real
  number is thirteen: `nanosleep|read (|posix_spawn|SDL_Delay` cannot see
  `Sleep`, `ReadFile` or `WaitForSingleObject`, and `crtffi.c` and `dosffi.c`
  each carry a whole second implementation behind `#ifdef _WIN32` — a Windows
  `tty_read_byte` and `tty_sleep_ms` beside the POSIX pair, a Windows
  `alg_libdos_spawn` beside the POSIX one. **A `#else` arm is invisible to a
  grep for the names in the `#if` arm**, and on this host only one of the two
  ever compiles. `file`'s copy loop is wrapped whole rather than per read, so
  its `fwrite` is covered as well — a tenth call the name-based audit missed
  for the same reason. All five cross-compile for Windows with mingw-w64,
  `-Wall -Wextra`, 0 warnings, and the object file references both
  `WaitForSingleObject` and `GetProcAddress`, which is the gate proving that
  branch really compiled rather than being skipped.
- ⚠️ **DECLARING BLOCKING WHILE HOLDING A POINTER INTO A GUEST Buffer IS SAFE,
  AND THAT IS A PROPERTY THIS LIBRARY NOW DEPENDS ON.** Two of the thirteen
  sites — `alg_libfile_read_into` and `alg_libfile_read` — hold `into` across
  the call, and before the declaration they were safe by construction because
  the collector **waited** for the thread. Declaring blocking lets a collection
  run concurrently, so it is the declaration that creates the question. The
  core's answer, checked on the collection paths rather than reasoned about: a
  body's address is **stable** across a collection, and that is part of the
  foreign-call contract rather than an implementation detail — `alg_buffer_bytes`
  is in `algol.h` and generated code calls it, so every foreign call that takes
  a Buffer already hands C a raw interior pointer and a moving collector would
  invalidate all of them at once. ⚠️ **Two things DO move or free those bytes
  and neither is a collection**: `buffer_reserve` reallocs when something
  appends past the capacity, and `Free` releases them outright. Neither is
  changed by the declaration, and both are an **ownership** question — one
  owner at a time — rather than a collector one.
- ⚠️ **A SHIM IS BUILT ONCE AND CANNOT KNOW WHETHER ITS CONSUMER WANTED
  CARRIERS, so a blocking declaration has to be safe with them off.**
  `build.sh` builds `lib*ffi.so` knowing nothing about the program that will
  load it, and `-DALG_CARRIERS` is a *program's* flag at a different build
  step — so a shim's blocking calls cannot be compiled conditionally.
  Measured 2026-12-14 on 0.7.7, with the red control first: `nm` finds
  `_alg_carrier_blocking` in a binary compiled **without** `-DALG_CARRIERS`,
  and a shim calling it answers correctly under the interpreter, the machine
  and both compiled builds, while the same shim with the symbol renamed dies on
  all of them. **The switch governs behaviour, not presence**, so a once-built
  shim may declare blocking unconditionally. That matters because the core put
  the main execution on the carrier roster the same day, which brings
  `threads`' own nap into scope for the rule.
- ⚠️ **STARTING A CARRIER SUCCEEDS IN A BUILD THAT HAS NONE, SO THE RAISE
  ARRIVES ASYNCHRONOUSLY — ASK FROM THE CALLING THREAD FIRST.** `-DALG_CARRIERS`
  is a *program's* flag and a shim is built once, which this file already
  records for `alg_carrier_blocking`; the rule was not applied to
  `alg_carrier_enter`, which **raises** when the switch is absent. The trap is
  that `alg_libthreads_carrier_start` **succeeds** there — creating the thread is
  all it does — and the thread raises afterwards, so a guest `try` around the
  start appears to catch something that is unwinding from a thread this
  execution is not waiting on. ⚠️ **Measured, and the control is what makes it
  this library's fault rather than the language's**: `threads`' own suite
  compiled without the switch **faults partway through** with
  `Uncaught: The program faulted.` and exit 70, where the same suite at the
  commit before this layer existed passes **34 of 34** in that configuration. A
  minimal program that catches the same raise and then allocates 50,000 times
  survives, which is why this cannot be found by reducing it. **The fix is to
  ask from the calling thread**: a shim entry that registers the *calling*
  thread and leaves again raises on the thread that caused it, the ordinary
  foreign-call shape, so no thread is ever created in a build that has none.
  ⚠️ **And that probe does not disturb the main execution's own registration** —
  it answers main's existing slot, **0** on the interpreter, the machine and a
  compiled program alike, and 200,000 allocations afterwards collect and finish
  in 0.19 s, where a genuinely lost registration hangs until killed. After the
  gate, `threads`' suite is **41 of 41 in four configurations**: interpreted,
  on the machine, compiled with carriers and compiled without.
- ⚠️ **"CANNOT USE A CARRIER" IS TWO UNRELATED REFUSALS AND A TEST THAT
  CONFLATES THEM IS WRONG IN ONE CONFIGURATION.** The tree walker declines
  handed work outright, so `alg_carrier_runnable` answers **0** there; a program
  compiled without the switch runs handed work perfectly well on its calling
  carrier and answers **1**, and fails only when a thread is wanted. The first
  version of these tests asserted `CarrierCanRun` answers 0 in the refusing
  branch and therefore **failed in the compiled no-switch build for a reason
  that was not the fault under test**. `threads` now records *why* the verdict
  came out as it did — `this build has no carriers`, `processor refuses handed
  work`, `a carrier could not be started`, `carriers run work` — and the
  refusing branches assert that the recorded reason agrees with what the
  predicate says independently, which is a check rather than a tautology.
- ⚠️ **A COMPUTATION THAT ALLOCATES ANSWERS DIFFERENTLY ON CONCURRENT CARRIERS —
  `DEFECTS.md` L-13, AND IT SHAPES WHAT A CARRIER TEST MAY DO.** A method that
  builds a String a step and sums the lengths disagrees **with itself**, both
  above and below the true figure, when several carriers run guest work at once:
  14 of 320 jobs in the reduction. Narrowed with the single-carrier control
  first — arithmetic across 8 carriers is **0 wrong of 960**, String building is
  **4, 13 and 8 wrong of 320**, and one carrier is **0 of 320**. So a carrier
  test here does **arithmetic**, which shows that work reached several carriers
  and ran once each just as well, and L-13 carries the allocation case with its
  own reproduction. ⚠️ **The first run of that narrowing reported "integer wrong
  320" and that was a hand-written constant, not a fault** — 60000 where the sum
  is 60100 — caught because the **control was wrong the same way**, which is the
  general rule: a failure that appears in the control as well as the experiment
  is in the instrument. Second time in one session that a figure written down
  rather than derived cost a round.
- ⚠️ **THE POOL'S WAIT IS THE FIRST BLOCKING DECLARATION IN THIS LIBRARY THAT IS
  NOT INERT, AND THE SUITE CANNOT SEE IT.** A pool carrier asleep on a condition
  variable is **registered and idle**, which is exactly what
  `alg_carrier_blocking` exists for: a collection started from another carrier
  waits on `parked + blocking` and a sleeping carrier reaches no safe point.
  ⚠️ **Removing the declaration and running the suite proves nothing** — 47 of 47
  both ways, because the pool tests allocate about 2,400 times and the collection
  threshold is 100,000. The discriminating control is one pool job that allocates
  **300,000** times while three workers sit in the wait: **0.83 s and exact with
  the declaration, killed at 100 s with stdout empty without it.** Same rule as
  the lost-leave measurement — **the pair has to separate before the numbers mean
  anything**, and a suite-sized workload is below the threshold where it can.
- ⚠️ **A READ-MODIFY-WRITE ON A GUEST GLOBAL LOSES UPDATES ACROSS CARRIERS, AND
  THAT IS WHY THE POOL'S QUEUE IS INTEGERS IN C.** Measured: twelve pool jobs
  each adding a fixed total into one module variable produced **eleven**
  increments — `16412`, which is exactly `11 × 1492` — while the count of work
  finished said twelve and every parcel reported having run. A read, an add and
  a write are three steps and nothing makes them one. So a guest `List` or
  variable must not be the hand-over between carriers; `threadsffi.c` holds the
  queue, and only handles from `Handoff` cross. Each pool job now writes **only
  what it owns**, and the aggregate is taken on the calling carrier afterwards.
  ⚠️ **One observation is enough for this, and that is not the usual rule** — it
  is an existence claim about a race, where a *liveness* claim needs repetition.
- ⚠️ **DERIVE A FIGURE IN A TEST RATHER THAN WRITING IT DOWN.** The assertion
  above also carried a hand-computed constant, `1692`, where the real total is
  `1492` — so the first failure had two causes at once and the wrong one was the
  more obvious. The test now reads the expected figure off one job and asserts
  the others match it, which cannot be wrong by arithmetic.
- ⚠️ **`check-reference.py` HAD H-5's FAULT TOO, AND EVERY REFERENCE EXAMPLE EVER
  RUN CHECKED THE INSTALLED C.** It copies `./*ffi.so` into its work directory
  and then ran a bare `algc` — so [FUN-017] resolved the shim **beside the
  running binary**, which is the Cellar, and the copies it had just made were
  never reached. It now copies the real processor into the work directory, the
  same thing `test.sh` does and for the same reason, and **honours
  `ALGOL24_PROCESSOR`**, which it silently ignored — so
  `ALGOL24_PROCESSOR=algvm ./test.sh` had never checked a single example on the
  machine. ⚠️ **It was found by the first examples that ever called a shim
  symbol which had not shipped**: three new `threads` examples answered
  `No foreign symbol 'alg_libthreads_cell_new'`, and that is also the whole red
  control — a symbol existing only in the local build was unreachable before and
  reachable after, which is exactly the claim. A perturbation was started and
  abandoned as redundant.
- ⚠️ **AND IT RAN EACH EXAMPLE WITH NO TIMEOUT, SO ONE LOOPING EXAMPLE HUNG THE
  WHOLE CHECK IN SILENCE.** The abandoned control rebuilt `alg_libmath_round` to
  answer `999999`, an example spun on it, and the script waited **thirty-six
  minutes** saying nothing. There is now a per-example limit —
  `EXAMPLE_SECONDS`, 60, overridable by `ALG_EXAMPLE_SECONDS` — counted as a
  **failure** and not a skip, because an example that cannot finish does not
  print what it claims. ⚠️ **A per-item timeout does not bound the run**: 130
  examples at 60 s is over two hours, which is why the control was stopped
  rather than waited out.
- ⚠️ **AN OFFLOADED BODY MAY USE `Sleep`, `CriticalSection` AND `Gate`, AND MAY
  SHARE THE LAST TWO; IT MUST NOT USE `Spawn`, `Synchronize` OR `Queue`.** Those
  three reach the scheduler's own collections, which the main carrier mutates,
  and they appear to work: nothing refuses, so the doc comment is all that
  stands between a consumer and a lost update.
  ⚠️ **THE FIRST HALF OF THAT WAS CLAIMED AS MEASURED IN v0.5.0 AND WAS FALSE.**
  What had been measured was a section created inside the body, which nobody else
  could want. `prism` shared one: four carriers adding 20,000 each gave about
  20,000 of 80,000, and a carrier's `TryEnter` answered True on a section the
  main program held. **A lock tested without contention has not been tested.**
  The cause was `Active`, which describes the main carrier and can be read from
  any: a body took itself for whatever main was resuming. So an offloaded
  `Sleep` also spun (1.61 s of CPU against 0.14) or raised `Only instances have
  fields.`, and `Gate` raced. ⚠️ **Ask `Running ()`, never `Active`**, outside the
  scheduler. `carrier var` would say the same and is deliberately not used: it
  would move this unit's floor from 0.7.0 to 0.8.0, and through 0.8.5 it is not a
  collector root in a program compiled without `-DALG_CARRIERS`.
  `NOTES-THREADS.md` §5, Fault 6.
- ⚠️ **READ THE DECLARATION THAT ALREADY EXISTS, WHEREVER IT LIVES — THREE
  HAND-WRITTEN SIGNATURES IN ONE DAY IS A HABIT AND NOT A LAPSE.** The rule
  below says to read `algol.h` for a runtime signature, and that was too narrow.
  The third instance had no header in it at all: a probe here was written as
  `function Stamp () : String` against `test.sh`'s own
  `function Stamp (Into : Pointer, Max : Integer) : Integer` over
  `int64_t alg_libmath_build_stamp (void *out, int64_t max)` — no parameters
  against two, a String against an integer. It answered
  `Uncaught: The program faulted.`, **and the correct declaration was in this
  repository, in the file being edited, ten lines away.** H-1 does not care where
  the right spelling was kept. ⚠️ **AND IT WAS REPORTED AS AN ANOMALY BEFORE IT
  WAS DIAGNOSED**, which cost the core a wrong explanation of their own — they
  offered the `bin` versus `libexec` wrapper, a true fact about kegs that did not
  apply, because the copy had come from `libexec` all along. **A fault in
  scratch code is this library's until measured otherwise**, and four variations
  (two names, `ALGOL24_LIB` set, the program copied local) ruled out everything
  except the signature.
- ⚠️ **AND A GUESS ABOUT SOMEBODY ELSE'S INTERNALS IS NOT THE SAME AS A GUESS
  ABOUT YOUR OWN INSTRUMENT.** Five inferences from here were overturned by the
  core while the measurements under them held, and every one was about the
  runtime's insides: the carrier widths, who owed an action on them, what the
  probe's `0` meant, and a guard that could not have fired. What was *right* in
  the same period was all about this library's own instruments — that the climb
  rather than the refusal was L-14's finding, that a fault seen once in three
  belonged in its own paragraph rather than folded into a count, and that a
  reproduction which will not transfer makes the difference between the two
  programs the evidence. ⚠️ **So the answer is not to stop reasoning about
  mechanism** — that was proposed here and the core refused it, correctly, since
  two of those three were mechanism judgements and keeping the fault separate is
  what found a second defect. **Mark which side of the boundary a guess is
  about**, and offer one about the runtime as a question rather than a finding.
- ⚠️ **THE CARRIER PRIMITIVES' SIGNATURES ARE IN `algol.h`, AND HAND-WRITING THEM
  FROM A DESCRIPTION COST A DAY'S LATENT H-1.** `algol.h` — the header this
  library already copies to compile a program, so reading it is not reading the
  compiler's sources — declares `int32_t alg_carrier_enter(void)`,
  `void alg_carrier_leave(int32_t)`, `int32_t alg_carrier_call(int64_t)`,
  `int32_t alg_carrier_runnable(int64_t)`, `void alg_carrier_blocking(int32_t)`
  and the three interlocked. `threadsffi.c` declared four of them by hand and got
  **three wrong**: `enter` as `int64_t`, `leave` taking `int64_t`, and the
  **handle narrowed to 32 bits** in both `call` and `runnable`.
  ⚠️ **AND NONE OF IT SHOWED UNTIL A NEGATIVE CAME BACK.** `enter` answered only
  small positive slots while a build without carriers **raised**, so the wrong
  width was indistinguishable from the right one — the upper half zero either
  way. 0.8.3 made that refusal a `-2`, and the same declaration then answered
  **4294967294**, which is `>= 0`, so the gate written specifically to stop a
  carrier starting in a build that has none **passed**, threads were created, and
  the suite faulted at its 25th test. Measured three ways through one symbol: as
  `int32_t` **-2**, as `int` **-2**, as `int64_t` **4294967294**. That is H-1's
  whole shape — not an error, a plausible wrong number — and the only reason it
  was found is that the fault was deterministic. ⚠️ **A leave must also be
  guarded**: three places here called `alg_carrier_leave` on whatever `enter`
  answered, which on a refusal gives back a slot that was never taken.
  **So: read `algol.h` for a runtime signature rather than writing one down.**
  ⚠️ **AND "NOTHING FOR THE CORE TO CHANGE" WAS TOO GENEROUS, WHICH THEY SAID
  RATHER THAN THIS FILE.** The header was right and hand-writing from a
  description was the fault — but 0.8.3 is what turned a **harmless** mismatch
  into a live one, a wrong width having been indistinguishable from a right one
  for as long as `enter` never answered a negative. That is the same reasoning
  the core applied when they declined to put a third value in
  `alg_carrier_runnable` — *a new value plants a bug in every caller already
  written* — not applied to `enter` one function along. Their action: `algol.h`
  now states the widths beside the declarations, that `-2` zero-extends to
  4294967294, that a `>= 0` test therefore passes, and that **the header is the
  authority over any description of it**. It ships with the release after 0.8.3,
  so until then the widths above are this file's record of them.
- ⚠️ **A RAISE BETWEEN AN ENTER AND A LEAVE LOSES THE LEAVE, AND A LOST LEAVE
  STOPS THE WORLD — MEASURED HERE, NOT INFERRED.** A scratch carrier that
  registers and then returns *without* leaving, which is what any raise between
  the two does, against a churn that forces a collection:

  | | the `leave` happens | the `leave` is lost |
  | --- | --- | --- |
  | 200,000 allocations | **0.34 s**, exit 0, full output | **killed at 60 s**, exit 142, **stdout empty** |

  The empty stdout is the signature: the `WriteLn` before the stall dies
  buffered, so the program looks like it never started. ⚠️ **AND THE FIRST
  ATTEMPT AT THIS TEST WAS A FALSE GREEN, WHICH IS THE PART TO KEEP.** At
  **60,000** allocations *both* arms completed and the hazard would have been
  retired wrongly — the churn never crossed the collection threshold, which is
  this file's own finding that `ALG_COLLECT_EVERY` is inert below the default.
  **So the admission gate for this measurement is that the pair SEPARATES**; the
  allocation count at which it does is the only proof a collection happened at
  all. The core's own reading of their runtime agrees and is stronger than
  anything measurable from here: `alg_raise` restores the root, hold and
  blocking depths and nothing else, and `alg_carrier_enter`/`leave` are the only
  writers of the roster. ⚠️ **The work's OWN raise is a narrower case and is
  closed in 0.8.1** — `alg_carrier_call` answers `2` instead of letting it
  through, the handler having read `on E : Any`, which matches nothing
  [VAL-005] where a bare `on` is the catch-all [STM-019]. That is the core's
  measurement and **is not verified here**, 0.8.1 not being installed. The
  catcher stays either way: it keeps the status honest, and it keeps the loop
  correct against a pre-0.8.1 binary.
- ⚠️ **A RAISE OUT OF HANDED-OFF WORK UNWINDS THROUGH THE C FRAME ON 0.8.0, SO
  PARK A CATCHER AND NEVER A BODY.** `alg_carrier_call` is documented as answering `0`
  for returned and `2` for raised, and ⚠️ **the `2` is unreachable**: measured
  on 0.8.0 with counters either side of the call, a `raise` inside the work
  leaves the wrapper **entered 1, left 0**, the status variable untouched at its
  sentinel, and the value arriving in the guest `try` **around the foreign
  call** — a raised instance with its `ClassName` intact. So it is an ordinary
  guest raise passing through. ⚠️ **The consequence is a hang, not a wrong
  answer**: a carrier body written the obvious way, `enter` then `call` then
  `leave`, **loses its `leave`**, the carrier stays on the roster, and the next
  collection waits on a thread that will never answer — the same no-diagnostic,
  no-exit-code, empty-stdout failure the blocking rule exists to prevent,
  arriving by a different door. The defence is the guest's: `threads` parks a
  private `Parcel.Run` whose whole content is a `try` around the consumer's
  body, so nothing reaches the boundary, the status really is only ever `0`,
  and the `leave` is reached. ⚠️ **Two further properties of a handle, neither
  briefed and both the queue's business:** it is **single-use** — `runnable` 1
  before, 0 after, and a second call raises `That handle names no handed-off
  work.` — and there is **no discard primitive**, so a handle parked where
  nothing can run it is a permanent entry in a collector root. That is every
  handle on the tree walker, which is why `CarriersRunWork` settles its verdict
  **once** and keeps it. And `runnable` answers the same `0` for *spent* and for
  *this processor refuses*, so it is safe to ask on a fresh handle and wrong to
  consult per item in a dispatcher, which would read a refusing processor as an
  empty queue and drop work while reporting success.
  ⚠️ **AND THIS LIBRARY'S OWN WRAPPER NORMALISES THAT ANSWER BY TRUTHINESS,
  WHICH IS A TRAP IF THE ENCODING EVER GROWS A THIRD VALUE.**
  `alg_libthreads_carrier_can_run` answers `alg_carrier_runnable (…) != 0 ? 1 :
  0`, so a `-1` meaning *this processor refuses* would arrive here as **1**,
  meaning *yes, runnable* — and `CarriersRunWork` would then start a carrier on
  the tree walker. It is this library's own `and`/`or` hazard wearing C
  clothing: a truthiness test applied to something that is not a Boolean. The
  wrapper is written this way deliberately against the encoding as shipped, and
  **it is the reason to ask for a separate handle-free predicate rather than a
  third value in this one.**
- ⚠️ **ONLY `alg_carrier_enter` NEEDS `-DALG_CARRIERS`.** Compiled twice from
  one source on 0.8.0: without the switch `Handoff` answers a handle,
  `alg_carrier_runnable` answers 1 and `alg_carrier_call` **runs the work**, on
  the calling thread, which is the only carrier there is. So the asymmetry this
  file records for `alg_carrier_blocking` extends to three of the five names,
  and a once-built shim's conditional problem is the one call that starts a
  thread.
- ⚠️ **A CARRIER TEST ASSERTS THE REFUSAL RATHER THAN SKIPPING.** The tree
  walker refuses carrier work by name — `A carrier can run only compiled work;
  compile the program.`, catchable as an ordinary String — and a test cannot ask
  which processor it is on, `ParamStr (0)` answering the source path under both.
  So `threads`' three carrier tests branch on `CarriersRunWork ()` and the
  **refusing** branch asserts `CarrierCanRun` answers 0 and the parcel never
  ran, rather than asserting nothing. Both branches are red-able, where a skip
  is a green that cannot fail. ⚠️ **And the count alone cannot tell the two
  branches apart** — 41 of 41 on both processors either way — so the proof that
  the machine took the carrier branch is a perturbation: `CarrierWhich` forced
  to `0` leaves `algc` green and takes `algvm` red on exactly that assertion.
- ⚠️ **POSIX declarations need a feature-test macro, and macOS needs a second
  one.** Under `-std=c11` glibc and musl hide `nanosleep`, `strdup`,
  `localtime_r`, `gmtime_r`, `clock_gettime` and the `drand48` family, where
  Apple's headers expose them whatever the standard asked for — so four of the
  shims failed to compile on Linux and nothing here would have shown it.
  `_XOPEN_SOURCE 700` asks for POSIX.1-2008 plus XSI; on macOS that makes the
  headers *stricter* and hides Apple's own additions, `_NSGetEnviron` and
  `TIOCGWINSZ` among them, so `_DARWIN_C_SOURCE` has to go back alongside it.
  Both lines precede every include. `crtffi.c` is the model.
- ⚠️ **A foreign declaration cannot be written once to serve both processors.**
  With `in 'lib….so'` the interpreter works and a compiled binary dlopens the
  library at run time *even when the symbol is linked into it*. Without the `in`
  clause a compiled binary is self-contained and the interpreter cannot resolve
  the symbol at all. `DYLD_INSERT_LIBRARIES` does not bridge it. The units keep
  the `in` clause because the tests run interpreted; `examples/build.sh --static`
  rewrites it out of a throwaway copy. See `examples/README.md`.
- ⚠️ **Keep the logic in Algol-24 and the C minimal.** Range checks and raises
  belong in the unit, where they are readable and testable; the C function
  should be only the primitive the language genuinely lacks. Make it total
  anyway, so a wrong caller gets a defined answer rather than UB.
- **Every `external` gets a test asserting a known value**, never merely that
  the call returns.
- ⚠️ **A stateful unit keeps its state out of `math`.** `math` is entirely pure
  functions, which is why `uses math` has no consequences and its tests can
  assert exact values. `random` is separate for that reason, not for tidiness.
  A test of anything stateful seeds it first, so the suite stays deterministic.

## Portability, and what has actually been measured

Checked on 2026-10-25 by compiling every shim in an Alpine container — gcc,
musl, `-std=c11 -O2 -Wall -Wextra`:

| | |
| --- | --- |
| `crtffi.c` `dosffi.c` `fileffi.c` `mathffi.c` `randomffi.c` `timeffi.c` | compile clean on Linux, **0 warnings** |
| `soundffi.c` `graphffi.c` | compile clean on Linux against `sdl2-dev`, **0 warnings** — `graphffi.c` including its 22 SDL wrappers |
| the six POSIX shims again | cross-compile for **Windows** with mingw-w64, **0 warnings** |
| all ten units | still pass on macOS afterwards |

⚠️ **Four of those six POSIX shims did NOT compile on Linux before this, and
nothing on macOS would have revealed it.** Apple's headers expose POSIX
declarations whatever `-std=` asked for; glibc and musl hide them. That is what
the `_XOPEN_SOURCE` / `_DARWIN_C_SOURCE` preamble is for, and why a portability
claim about this library should be compiled rather than reasoned about.

**What is NOT verified, and should not be claimed:**

- ⚠️ **No unit has been *run* on Linux**, only compiled. `algc` here is a macOS
  binary, and building the compiler is outside this repository's remit — so the
  Algol-24 half of every unit is unexercised off macOS. Compiling the C is the
  most this project can honestly check by itself.
- ⚠️ **`profiler` HAS been run on Linux, by the core and not here.** Reported
  2026-12-24 from an aarch64 Ubuntu 24.04 container, gcc 13, against library
  v0.6.0 and the core's 0.9.0 branch: `--test profiler.a24` passes all 55 on
  `algc --ffi` and on `algvm`. A shim's `dlsym` finds the `alg_profile_*` names
  and `alg_carrier_blocking` in `algvm`, and in a compiled program **only when
  it is linked with `-rdynamic`**; without the flag it finds none of them. A
  Linux `algc --ffi` as 0.8.12 builds it exports none either, and 0.9.0's build
  passes the flag. ⚠️ **So the five shims that probe for
  `alg_carrier_blocking` take their no-op path on a Linux tree walker before
  0.9.0, and in any Linux program compiled without the flag.** This is the
  core's measurement, which is why `REFERENCE.md`'s `ProfileStart` entry states
  the requirement outright.
- ⚠️ **Windows has been RUN, once, and what that covers is narrower than
  "supported".** On 2026-11-14, on a Windows 11 machine under MSYS2 MINGW64
  (gcc 16.2, SDL2 2.32, libffi 3.8), with `algc` 0.4.0 built `--ffi` from the
  compiler's `windows-fixes` branch (schildawg/algol24#23): every unit's
  suite passes, `check-reference.py` runs 120 examples with 0 wrong and skips
  `Exec`'s as POSIX-only, and `examples/check.sh` agrees three ways. Getting
  there took six fixes here and three in the compiler's runtime; the
  library's own were `trunc`/`llrint` moving into `mathffi.c`, `FullPath`
  learning drive letters, `DiskFree` refusing a missing path, UTF-8 in
  `check-reference.py`, and `--export-all-symbols` for the static example.
- ⚠️ **`crt` has painted a real console, and its keys are half-checked.**
  Its tests run with no terminal attached, so the first real run was
  `examples/ide-crt.a24` in a Windows 11 console — and every frame drew as
  mojibake, `╔═══` as `â•”â•â•`. Not ANSI, which was on: the CODE PAGE, the
  console decoding crt's UTF-8 as OEM 437. `tty_raw` now switches both code
  pages to UTF-8 and restores them on leaving. Verified by attaching to the
  running program's console from outside and reading modes, code pages and
  the painted rows back. The key reader was then checked by hand on
  2026-11-14 — arrows dragging Watch over Notes, Tab, Home, a resized window
  and Esc — and behaved, so `crt` has now driven a real Windows console end
  to end.
- ⚠️ **`Exec`'s Windows quoting is TESTED now, by a child built for it.**
  No program Windows ships reports its argv as `CommandLineToArgvW` splits
  it, so `./build.sh` compiles `dosargs.c` there into one that does, and
  `Exec Passes Its Arguments To The Program` hands it fourteen hard cases —
  spaces, an empty string, a lone quote, backslash runs before quotes and at
  the end, cmd's metacharacters, `%PATH%`, and `café ✓`. Every ASCII case
  survived the existing quoting; the non-ASCII one did not, because
  `CreateProcessA` decodes by the ANSI code page, and `dosffi.c` now widens
  the line and calls `CreateProcessW`. A deliberately wrong argument answers
  `114`, so the test cannot pass vacuously. The signal test still skips on
  Windows, which has no signals. And `graph` and `sound` ran under SDL's
  dummy drivers only.
- ⚠️ **Every Windows call that takes or answers text is WIDE now.** The
  narrow ones — `fopen`, `stat`, `remove`, `rename`, `opendir`, `getenv`,
  `_environ` and the `A` entry points — decode by the ANSI code page under
  msvcrt, so a non-ASCII path or variable meant something else. `fileffi.c`
  routes every path through seven wrappers (`path_stat`, `path_fopen`, …) that
  widen once and call the `_w` form; `dosffi.c` does the same for the disk,
  the environment and `Exec`. The compiler's runtime had the identical fault
  in `TextFile`, `MkDir`/`ChDir`/`GetDir`, `Entries`, `FileExists`,
  `LoadLibrary` and `main`'s `argv`, fixed on the same branch.
- ⚠️ **A round trip CANNOT catch this, which is the lesson.** Mangling every
  name the same way, the narrow `file` found, read, renamed and listed its own
  files perfectly — `A Non-ASCII Name Means The Same File Throughout` passed
  against the broken shims. Only a name made by someone else shows it: git
  checks `testdata/日本 ✓.txt` out under its real name, and the narrow calls
  looked for `æ—¥æœ¬ âœ“.txt`. That fixture is what holds the fix, and it is why
  `testdata/**` is byte-exact in `.gitattributes`. Likewise `GetEnv` is held by
  a value `test.sh` exports, and `Exec` by `dosargs.exe`.
- ⚠️ **The run went through Git for Windows' default `core.autocrlf=true`**,
  so every source was CRLF on disk. Nothing here minded, but a Windows
  result is a result for that checkout.

### The Windows branches, and what they cost

⚠️ **`crtffi.c` keeps one implementation and a platform layer of six
primitives**, not scattered `#ifdef`s: `tty_is_terminal`, `tty_size`,
`tty_raw`, `tty_read_byte`, `tty_sleep_ms` and `tty_write`. Everything above
them is platform-free. Add a seventh only if a real host forces it.

Three things in that port are worth knowing:

- **`ENABLE_VIRTUAL_TERMINAL_INPUT` is load-bearing.** With it the console
  translates arrow and function keys into the same ANSI escapes the unit's
  decoder already reads, so the key reader needs no Windows branch at all.
  Without it they arrive as Windows key records and nothing decodes them. The
  output side needs `ENABLE_VIRTUAL_TERMINAL_PROCESSING` for the same reason,
  and both want Windows 10 1511 or newer.
- **The console poll must peek, not just count.** A console input queue holds
  resize, focus and mouse records as well as keys, so asking whether the queue
  is non-empty and then reading would block on a resize. Non-key records are
  discarded until a key is at the head.
- ⚠️ **`Exec` cannot keep its POSIX contract on Windows.** `CreateProcess`
  takes a command *line* and offers no vector form, which is the exact hazard
  `Exec` exists to avoid — so `dosffi.c` rebuilds the line with
  `CommandLineToArgvW`'s quoting rules, doubling backslash runs before a quote
  so the child reconstructs the arguments that went in — measured exact by
  `dosargs.exe`, and passed through `CreateProcessW` so UTF-8 text survives
  too. And Windows has no
  signals, so the documented "128 plus the signal number" has no meaning
  there: a faulting process answers its NTSTATUS, a large number rather than a
  small one.

⚠️ **`random` stopped borrowing libc's `drand48`, and that was a Windows
fix.** The unit declared it with no `in` clause, resolving out of the running
program — fine wherever libc has the XSI family, impossible on Windows, which
has none. `randomffi.c` now carries the generator. POSIX specifies the
algorithm exactly rather than leaving it to an implementation, so this changes
no stream: measured bit-identical against the platform's own over 4000 draws
across four seeds, and all five `random` reference examples still print what
they claimed. A seed now answers the same sequence on every platform, which it
did not before.

### How `graph` stopped being macOS-bound

It used to declare SDL's own entry points, naming
`/opt/homebrew/lib/libSDL2.dylib` in twenty-four `external` clauses. Renaming
our own shims could not fix that: the literal was an absolute path to somebody
else's library, and SDL is `/usr/lib/<triple>/libSDL2-2.0.so.0` on Debian,
`/usr/lib64/…` on Fedora, elsewhere again on Alpine and MSYS2.

So `graphffi.c` now carries a thin wrapper per call and the declarations name
`libgraphffi.so`, with `sdl2-config` resolving SDL at build time — the pattern
`sound` already used by linking SDL in C rather than declaring it.

⚠️ **The declarations keep SDL's own names**, so a call site still reads as
the SDL call it is; only where it resolves from changed. Do not rename them to
match the wrappers.

**It also closed two bugs, which is why this was worth more than portability.**

1. `SDL_GetError` and `SDL_GetWindowTitle` answered a `String` from C, which
   this file forbids outright — a String returned from C borrows the bytes
   (H-2). `SDL_GetError` had nine call sites and two held the borrowed pointer
   across further SDL calls, one across the whole of `CloseGraph`, so the
   message raised could be whatever SDL had written since. Both now copy into
   a caller-owned Buffer. **No foreign declaration in this library answers a
   String any more**, and that is worth keeping true.
2. Twenty-four hand-copied prototypes were twenty-four unchecked signatures
   (H-1). A wrapper is compiled against SDL's real headers, so a mismatch is a
   compile error instead of a plausible wrong number.

## Both processors install a copy of this library, and resolve it first

⚠️ ⚠️ **`./test.sh` RUNS THE PROCESSOR FROM A COPY, AND THAT IS WHAT MAKES IT
TEST THIS LIBRARY'S OWN C.** Do not change it back to a bare `algc`.

[FUN-017] searches a bare library name **beside the running binary** first,
then an installed library, then the working directory — and both formulae now
install a snapshot of this library's `lib*ffi.so`. So a processor on the `PATH`
resolves the *installed* shim and never reaches the one `build.sh` just wrote.
Measured 2026-12-11 on 0.5.7 with `alg_libmath_round` rebuilt to answer
`999999`:

| | `math`'s suite |
| --- | --- |
| `algc` from the `PATH` | **All 78 tests passed** — silently green about code it did not run |
| the real binary copied beside the shims | **6 of 78 failed** — caught |

⚠️ **AND THE THING ON THE `PATH` IS NOT THE BINARY.** Homebrew installs a
shell wrapper, so copying what `command -v` finds copies a script whose `exec`
lands back in `libexec` — the install again:

```sh
$ cat /opt/homebrew/bin/algc
#!/bin/sh
ALGOL24_LIB="/opt/homebrew/Cellar/algol24/0.5.7/libexec/lib" \
exec "/opt/homebrew/Cellar/algol24/0.5.7/libexec/algc" "$@"
```

`test.sh` reads that `exec` target, copies the real executable here, and runs
the suite through it. ⚠️ **A symlink does not work** — it is resolved, so the
search starts from the real location.

⚠️ **A build stamp keeps it honest.** `build.sh` hashes every shim source into
`ALG_BUILD_STAMP`, compiles it into `libmathffi.so` and writes `.build-stamp`;
`test.sh` asks the resolved library for it through `alg_libmath_build_stamp`
and **refuses to run** if the answer differs. An installed copy has no such
function, so the check cannot pass against one. That is the guard against this
regressing quietly a second time. `DEFECTS.md` **H-5** has the whole account;
its library half is closed and what remains open is the compiler's diagnostic.

⚠️ **`ALGOL24_PROCESSOR` picks another one** —
`ALGOL24_PROCESSOR=algvm ./test.sh` runs every unit on the bytecode machine
through the same copy. That is the right way to get the VM coverage an earlier
`test.sh` change reached for by swapping `algc` out, which would have lost the
interpreter and tested the installed shims anyway.

⚠️ **The wrapper also CLOBBERS `ALGOL24_LIB`**, which defeated this file's own
claim about it for as long as the wrapper has existed. See the `graph` note
below.

⚠️ **This file said the opposite until 2026-12-11, and the claim was true when
it was written.** It read: "The `algol24` formula ships **no** `.so` at all,
which is the whole reason `algc` never meets any of this and `algvm` always
will." Measured on 2026-11-12 at 0.3.2 that was correct — `algol24` shipped
**0** shared objects. At 0.5.7 it ships **8**:

```console
$ ls /opt/homebrew/Cellar/algol24/0.5.7/libexec/lib/*.so | wc -l
       8
```

So what was an `algvm`-only hazard is now **both processors'**, and a sentence
that was a measurement became a falsehood without anybody editing it. ⚠️ **A
claim here about what a formula ships has a shelf life; re-measure it rather
than reading it.**

⚠️ **Nothing redirects it.** Tried on 0.5.7 against a working-directory
`libmathffi.so` holding a symbol the bundle lacks: `DYLD_LIBRARY_PATH`,
`DYLD_FALLBACK_LIBRARY_PATH` and `ALGOL24_LIB` all still answer
`No foreign symbol`. Only an **absolute path** in the `in` clause reaches it —
and an `in` clause takes a string literal and cannot ask what host it is on, so
there is no library-side fix. The precedence is the compiler's to change.

⚠️ **What this does to a verification claim in this file.** The green suites
recorded through library v0.3.1 ran on `algc` 0.3.2, when the formula shipped
no `.so`, so those did exercise the local C and stand. The 0.4.1 check recorded
on 2026-11-14 **cannot now be confirmed either way** — that version is
uninstalled and it is not known when the bundling began. Read it as covering
the Algol-24 half only.

### The bytecode machine is still its own install

⚠️ **`algvm` is its own Homebrew formula and it bundles a snapshot of THIS
library.** Checked 2026-11-12 on 0.3.2 and still so at 0.5.7:
`/opt/homebrew/Cellar/algol24-vm/<version>/libexec/lib/` holds the units,
`REFERENCE.md`, `graphfont.hex`, `beep.wav` **and every `lib*ffi.so`**. The
`algol24` formula now holds the same, which is the change above.

⚠️ **The two kinds of file resolve in OPPOSITE orders, and that is the fault.**
Measured 2026-11-14 on 0.3.2:

| | searched first |
| --- | --- |
| a `.a24` unit | the **working directory** |
| a `.so` shared object | the VM's **bundled `lib/`** |

So the VM pairs *new* Algol-24 source with *old* C. Neither half is wrong
alone; the pairing is. A shim rebuilt here is invisible to the VM until the
formula is rebuilt, and a new `external` answers
`No foreign symbol 'x' in 'lib….so'.` under `algvm` while working perfectly
under `algc`.

⚠️ **It is PRECEDENCE and not blindness, which this file got wrong at first.**
It used to say "there is no way to point the VM at a working copy"; that is too
strong. The VM reads the working directory perfectly well — a `.so` whose
*name* the bundle does not carry resolves there under `algvm` exactly as under
`algc`, measured with a throwaway `libprobeffi.so`. The failure needs the
**filename to collide** with a bundled one: the VM finds the bundled file,
`dlopen`s it, `dlsym` misses, and it reports failure instead of trying the next
candidate directory — stopping at the first *file* rather than searching on for
the *symbol*. ⚠️ **`ALGOL24_LIB` does not redirect `.so` resolution either**,
so there is no environment variable out of it.

⚠️ **There is no library-side fix, and the dodge that works is not one.** An
`in` clause takes a string literal and cannot ask what host it is on, so a
declaration cannot branch. Naming new symbols into a *new* `.so` the bundle
does not carry would resolve — for exactly the reason above — and is a trick
rather than an answer. The fix is the VM's search order, in the compiler
project.

⚠️ **This bit for real in library v0.3.0, and was resolved by the 0.4.1
formulae.** Windows needed `Int` and `Round` to stop resolving `trunc`/`llrint`
out of the running program, so they moved behind
`alg_libmath_int`/`alg_libmath_round` in `mathffi.c` — correct, and it broke
four units under `algvm` until the formula moved: `math` 17 of 78 failing,
`random` 17 of 95, `graph` 64 of 435, `sound` 29 of 92, every one of them
`No foreign symbol 'alg_libmath_int'`. The units that reach `math` are exactly
the ones that broke. **So a release that adds a shim symbol has an ordering
requirement:** the library ships, then `algol24-vm` is rebuilt against it.
`algol24-vm` 0.4.1 bundles library v0.3.1 and all four units pass there again,
checked 2026-11-14.

⚠️ **An earlier version of this paragraph said "v0.2.1", which is a release
that does not exist.** The number was written while that was the plan and not
corrected when the release went out as v0.3.0 instead. A version named in this
file should be checked against `git tag`.

⚠️ **So "works on all three processors" has to be CHECKED on three, and this
file claimed two for a while.** `algc file.a24` is the tree-walker,
`algc --compile` plus `cc` is the C, and **`algvm file.a24` is the third** —
there is no `--vm` flag on `algc`, which is what made it easy to miss. A unit
with no C is testable on the VM the moment it is written: `testing`, `strings`
and `reflect` each pass their whole suite under `algvm --test`. A unit with
*new* C is not testable there at all until the formula moves.

⚠️ **`ParamStr (0)` answers the `.a24` source path under BOTH the interpreter
and the VM**, and the binary only when compiled. Measured on 0.3.2. Anything
re-executing the running program therefore needs the processor's own path from
somewhere else off the compiled path, and `dos.Exec` will not `PATH`-search for
it.

## The Library Reference

`REFERENCE.md` is patterned after Turbo Pascal's reference. Entries are
**alphabetical across the whole library**, not grouped by unit, and each has
exactly these sections in this order:

**Name** (with kind and unit) · **Function** · **Declaration** · **Remarks** ·
**See also** · **Example**

⚠️ **A documented signature must be the real one, parameter names included.**
The language has named arguments, so `Line (X1: 10, …)` is a call a reader
may write from the reference — which makes a parameter renamed for the
implementation's convenience a lie the reader trips over. Where a parameter
would shadow a field, name it for what it is anyway and reach the field
through `this`.

⚠️ **Every example must be run before it goes in, and its stated output must be
what it actually printed.** The reference is what a user trusts when the source
is not to hand, so an example that does not compile — or that claims output it
does not produce — is worse than no example. They are cheap to re-verify in
bulk: extract each ```algol24``` block paired with its ```console``` block, run
it, and diff.

⚠️ **A reference entry is part of the assignment, not a later tidy-up.**

## Language points that bite

Learned here, by use:

- ⚠️ **IDENTIFIERS ARE CASE-INSENSITIVE [SRC-011], and this file did not say
  so until 2026-12-13.** `Thing`, `THING` and `thing` are one variable, and a
  duplicate differing only in case is refused as `'xyz' is already defined.`
  Two consequences bite. An identifier may not be spelled like a keyword **in
  any case** [LEX-009], so `function Try (…)` answers `Expect function name.`
  and `var In := …` answers `Expect variable name.` — the latter already
  recorded below, and now explained rather than merely listed. And an `except`
  arm's `on e : T` shares a name with any enclosing `E`, which is how
  `DEFECTS.md` **L-9** was found: interpreted, the arm writes through and
  silently replaces the outer variable's value *and type*. ⚠️ **Do not reuse a
  name between a handler arm and its enclosing scope**, whatever the compiler
  settles on, and prefer a specific arm name — `Err`, not `e` — where anything
  of that name is in scope. ⚠️ **L-9 is CLOSED in 0.7.1 and [STM-017] now
  states the scoping outright**, so this is a readability rule rather than a
  correctness one — worth keeping as one, since a reader still has to work out
  which `Err` an arm means.
- ⚠️ **A CLASS DECLARED INSIDE A BODY DOES NOT COMPILE, and it is not refused
  by name.** The interpreter and the VM run it; the C back end warns
  `Undefined variable 'Derived'.` at compile time and emits a program that
  raises the same thing at its first use, exit 70. That is `DEFECTS.md`
  **L-12**, the core's DEF-41. Only `threads.a24` does it — six classes inside
  test blocks — which is why **that unit's suite cannot be compiled** while
  every other unit's can. Declare a class at the top level unless it is in a
  test that will never be compiled, and do not read "the unit compiles" as "its
  tests compile". Measured 2026-12-13 on 0.7.1. ⚠️ **CLOSED in 0.7.2 the same
  day** — `threads`' suite now compiles and answers `All 34 tests passed` — so
  a class in a body is legal everywhere again. The distinction between
  compiling a unit's suite and compiling a consumer of it is the part worth
  keeping.
- ⚠️ **TWO QUESTIONS ABOUT ONE INSTANT MUST SHARE ONE `clock ()` READING.**
  `threads` shipped a scheduler whose "is anything due?" and "is anything
  sleeping?" each read the clock for themselves, which made them disagree about
  the same moment roughly once in twenty-five runs and raise a deadlock about a
  thread with a millisecond left to sleep. With the clock quantized to a
  millisecond the wake time can sit 200 **nanoseconds** past the tick the first
  question read, so it is skipped as not yet due and then seen by the second,
  a tick later, as not sleeping. The fix is to pass the instant in rather than
  to widen a comparison. ⚠️ **And a liveness property needs REPETITION to be
  tested, not one run** — the suite was green on the first 33 runs anyone did.
- ⚠️ **`clock ()` ticks at ONE MILLISECOND, which bounds any deadline built on
  it.** Measured 2026-12-13 on 0.7.0: the smallest observable step is
  0.999928 ms. It answers seconds as a Double [RT-012] — already recorded —
  but the *resolution* matters separately for anything slicing a frame, since a
  budget below a millisecond is not expressible and a 16 ms frame divides into
  sixteen measurable slices at best. A deadline-driven loop that looks like it
  gives way a thousand times a frame is really measuring the clock.
- ⚠️ **`Coroutine (Body)` answers an UNTYPED expression, so a declared
  `Coroutine` variable or field cannot be written.**
  `var C : Coroutine := Coroutine (Body);` is refused with
  `Expected Coroutine, found an untyped expression.`, while
  `var C := Coroutine (Body);` and `var C : Any := …` both work and
  `C is Coroutine` is true in each. So a class holding one declares the field
  `Any` — which is what [VAL-001] does to every untyped answer, the same cost
  `Abs` and `Sqr` impose below, except that `Coroutine` is not
  type-preserving and always answers the one type. Measured 2026-12-13 on
  0.7.0.
- ⚠️ **Bitwise operators arrived in 0.1.6 — `&`, `|`, `^`, `~`, `<<`, `>>`
  [EXP-023, EXP-024] — and `and`/`or` are still NOT them.** The old hazard
  remains underneath: `and` and `or` test truthiness and yield an *operand*
  [EXP-010], so `6 and 3` is **3** where `6 & 3` is 2. Since 0.1.6 handing
  either an Integer **warns** and names the bitwise operators, which closes
  most of `DEFECTS.md` H-3. That warning went to **stdout** until 0.3.2 moved
  it to stderr (L-4, closed), so a unit using `and` on an Integer no longer
  adds a line to every consumer's output — but no unit here does it anyway,
  checked by compiling all ten, and the semantic trap above is the reason
  rather than the stream.
- ⚠️ **`^` is FASTER than a foreign call, so bit work needs no C.** Measured
  over three runs: the native operator 1.87 µs a call against `alg_xor`'s
  7.6 µs, the FFI overhead dwarfing a one-instruction operation — and against
  547 µs for the hand-rolled `div`/`mod` version this file used to recommend
  against. `graph`'s `XorWords` and its C are gone.
- ⚠️ **`^` does not narrow to 32 bits, where the C it replaced did**, and that
  changed a behavior for the better. `alg_xor` masked and sign-extended, so an
  out-of-range color silently drew a wrong pixel in `XorPut` while `CopyPut`
  already raised on the same value. `Buffer.PutInt` refuses anything outside
  int32, so the operator makes the two write modes agree. `SetColor` is now
  bounded at `White + Blink` as well, which stops such a color reaching either.
- ⚠️ **`div` truncates toward zero, and `>>` floors, so they are not the same
  thing.** `-7 div 2` is `-3` where `-7 >> 1` is `-4` — and now that both
  spellings exist this matters more, not less, since they disagree on exactly
  the negative values nobody checks. A right shift is **arithmetic**: the sign
  carries in. The `+ 4294967296` that used to bring a negative word into range
  before a `div` is **gone from both units** — a following `& 255` discards the
  sign-extended bits, so the correction was never needed once a mask followed
  the shift. Seven sites converted, equivalence proven over the int32 range
  first; `DEFECTS.md` H-3 has the detail.

- ⚠️ **An extension's visibility is per-file and non-transitive, so every
  consumer must say `uses` of the unit itself.** Since 0.1.5 a top-level
  subprogram marked `extension` may also be called on its first parameter —
  `Trim (S)` and `S.Trim ()` both, always [FUN-015]. But [MOD-015] finds one
  only among the extensions visible in the file being compiled, so a unit that
  `uses strings` internally does **not** give *its* importers `S.Trim ()`.
  Measured: a program importing a unit that imports the extension reaches the
  ordinary function fine and answers `Undefined property 'Upper'.` for the
  method spelling. This is the same non-transitivity that made `crt` duplicate
  `graph`'s constants, and it applies to method syntax too.
- ⚠️ **A member of the name always wins, and the warning that says so went to
  stdout until 0.3.2.** `x.f` resolves to a member first [EXP-022] and reaches
  an extension only where the program was an error before, so nothing already
  written can change meaning. Where a member hides a visible extension the
  compiler warns and names the class; that warning is on **stderr** since
  0.3.2 (`DEFECTS.md` L-4, closed), where it used to be on stdout. ⚠️ **So
  naming an exported extension clear of consumers' member names is no longer a
  correctness constraint, and it was a real one** — a clash used to add a line
  to a consumer's own output, which is what ruled out the obvious names for a
  reflection unit. A clash now costs a diagnostic on stderr and nothing else.
  The check is also **receiver-type aware**: an extension on `String` does not
  disturb `Map.Contains`.
- ⚠️ **Extensions do not remove the surface-first aliases.** The 59 delegates
  in `graph` and `crt` go the other way — they give a *method* a free-function
  spelling, `Line (V, …)` for `V.Line (…)` — where `extension` gives a function
  a method spelling. `ViewPort` already has a `Line` member, so step 1 of
  [EXP-022] answers it; there is nothing for an extension to add. The aliases
  stay hand-written.
- An extension's receiver must have a **written type**, and a declaration with
  no parameters at all is refused. `extension` is also refused on a method, a
  constructor, a nested subprogram and a `property`. It is **not** a keyword
  [LEX-011] — `var extension := 8;` still compiles.

- ⚠️ **A type-preserving routine must be written untyped, and that costs the
  caller something.** `Abs`, `Sqr`, `Min` and `Max` take their result type from
  their argument, which falls out of the arithmetic rather than being arranged.
  A value of type `Any` is not assignable to a written type, so
  `var N : Integer := Abs (-5);` is **refused**, while `Abs (-5) + 1`,
  `Take (Abs (-5))` and `var N := Abs (-5);` are all fine.
- ⚠️ **A type error inside a `uses`d unit reports the wrong line.** The caret
  lands on that line number of the *root* file. The message is right; the
  location is not.
- ⚠️ **A `test` block takes no `var` section.** `test 'X'; var … begin` is
  refused with `Expect 'begin' before test body.` — declare inside the body
  instead, as `var Raised := False;`.
- ⚠️ **Negative zero cannot be made with `0 - 0.0`**, which is `+0.0` by IEEE.
  Write the literal `-0.0`. And `-0.0 = 0.0` is **true**, so an assertion about
  the sign of zero has to compare `Str (…)` or the sign of `1.0 / …`; comparing
  the values passes whether or not the code under test is right.
- ⚠️ **`else` is preceded by `;`, which is the opposite of Pascal.**
  `if C then A := 1; else A := 2;` compiles; leaving the semicolon out answers
  `Expect ';' after expression.` Standard Pascal forbids exactly that semicolon,
  so the habit is actively wrong here.
- `const` is declared with `:=`, not `=` — `const Pi := 3.14…;`.
- `mod` keeps the sign of its left operand, so `-3 mod 2` is `-1`. An oddness
  test must be `<> 0`, never `= 1`.
- `/` is **real division** and always answers a Double. `div` and `mod` are the
  Integer pair, both refuse a Double rather than truncating, and both are the
  only things that raise on a zero divisor — `7 / 0` is `Infinity`.
- Strings are 0-based, `Pos` answers `-1` when absent, and there are **no
  backslash escapes** — `#10` is a newline, `#27` is ESC.
- A one-character literal is a **Char**, and a Char is a distinct type: `Ord`
  and `Succ` take one where `Ord ('A' as a String)` answers `Ord failed: 'A'
  has no ordinal.` ⚠️ **But since 0.3.0 the two COMPARE EQUAL** — `'A' =
  Str ('A')` is true, in both directions, and a Char key matches a String
  lookup in a Map. So `Str (…)` on the literal side of a comparison is no
  longer needed. The existing `Str ('x')` calls in assertions are harmless and
  stay, because removing them would raise this library's compiler floor from
  0.1.6 to 0.3.0 for no behavioural gain; **do not add new ones.**
- An apostrophe inside a string literal is doubled — `'Argument''s'`.
- Truthiness: `nil`, `False`, the Integer `0` and an enum member with ordinal 0
  are falsey; `0.0`, `''` and any Char are truthy.
- Accumulate text with a `Buffer` for anything large.

## Editor

The VS Code extension is symlinked from the compiler repository:

```sh
ln -s ~/workspace-copilot/algol24/vscode ~/.vscode/extensions/algol24-0.1.0
```

Since 0.1.4 it finds a compiler rather than assuming one — the
`algol24.compilerPath` setting, then `bootstrap/algc` in the workspace, then
`algc` on **PATH**, which is this repository's case — so both its Interpreted
and Compiled test profiles work here with nothing to arrange. The
`bootstrap/algc` shim this repository used to carry is gone.

⚠️ **Code Runner is told separately, in `.vscode/settings.json`.** It knows
nothing about `.a24` and answers `Code language not supported or defined.`
until mapped, which is what that file does — for the language id *and* the
file extension, since the second is what works when the Algol-24 extension
is not loaded. It runs `cd "$workspaceRoot" && algc …`, and the `cd` is not
decoration: `uses` and `external … in 'lib….so'` both resolve against the
working directory, so a demo run from `examples/` finds neither its units nor
the library's own C without it.

Run Code is interpreted only, deliberately; the extension's own **Run File
(Compiled)** and **Run File Through Both Processors** cover the rest.

## Finished documents

⚠️ **A plan or proposal whose work is done moves to `finished/`, and is not
deleted.** Each records *why* a thing is the way it is, and that reasoning
outlives the decision — more than one has been re-read to answer "was this
argued, or assumed?" `finished/README.md` says what each asked for and what
became of it.

Five of the seven were asks made to the language project as a user of it, and
four were accepted — extension functions in 0.1.5, bitwise operators and
number formatting in 0.1.6, reflection in 0.3.1. The fifth,
`PROPOSAL-SHIM-RESOLUTION.md`, was **declined**, and belongs there for it:
`finished/` is not a record of successes, and the ground a refusal rests on is
what the next ask needs to know before it is written. ⚠️ **A proposal is not
a record of what shipped:** each says what this library wanted, the compiler
decided, and where the two differ the document says so at its top.

Five live documents sit in the root rather than in `finished/`. Two of the five
that were live earlier on 2026-12-11 moved to `finished/` the same day:
`PROPOSAL-REFLECTION.md`, accepted, shipped in 0.3.1 with its unit built, and
`PROPOSAL-SHIM-RESOLUTION.md`, declined. What is left:

- `PROPOSAL-MATH.md` is **`prism`'s ask to this library** rather than an ask to
  the core — eleven `math` functions, each one `prism` wrote for itself, plus
  typed `Min` and `Max`. Reviewed on 0.5.7 with the findings on top and the ask
  left unedited: ten recommended, `EnsureRange` recommended as **`Clamp`**
  instead, and the typed overloads declined because they would start warning on
  32 positional call sites here — 10 of them in `REFERENCE.md` — where the
  blocker is assignability rather than overload selection. ⚠️ **It is ON HOLD
  as of 2026-12-11**, at the user's direction, while the way an ask is made
  from here is reviewed. Nothing in the review is withdrawn and no code was
  written against it.
- `PROPOSAL-TYPE-PARAMETERS.md` asked the core for
  `function Min (A : T, B : T) : T` and is **unanswered.** ⚠️ **It recorded an
  answer that has since been withdrawn, and this file carried that answer as
  settled fact.** The core's `PROPOSAL-UNTYPED-ASSIGNMENT.md` — which proposed
  making all five of [VAL-001]'s assignment contexts accept an untyped
  expression, retiring the 101 casts with no new syntax — is **not in the
  compiler repository, tracked or untracked**, checked 2026-12-11; it was never
  committed, and the work behind it was stopped as running against the
  specification — the core's account of it rather than anything measured here. ⚠️ **A reply read from a working tree is not a decision**,
  and two documents here cited one as though it were. What survives is what
  was *measured* in this repository: two of this proposal's own open questions
  were errors — refusing a mismatched `T` would have broken working programs,
  and not checking the body is *required* rather than merely cheapest, since
  `Abs` and `Sqr` do arithmetic on it — and the `of T` spelling it had not
  found.
- `DEFECTS.md` **L-7** came out of that same review, and ⚠️ **this summary
  of it was WRONG until 2026-12-12.** It said a declared return type is
  *enforced by nothing*. It is enforced: a known mismatch **raises**, and the
  checker reads **inferred** types and follows them through a local —
  `const Label := 'text';` returned from a `: Integer` function is refused.
  What is not enforced is the **untyped** path, and the defect is a
  **laundering** rather than a gap: the same value is refused by
  `var N : Integer := Untyped ('a string');` and **accepted** through
  `function Lie () : Integer`, after which `N` holds a String and
  `N is Integer` is false — compiled as well as interpreted. [VAL-001] and
  [VAR-006] are both on the refusing side, the second naming the C back end as
  the reason a written type has to be trustworthy.
  ⚠️ **CLOSED on 2026-12-15 as a WARNING, by the user's decision.** 0.8.4's
  [ERR-010] warns at every untyped site meeting a written type — a declared
  return and a field write, the two contexts that turned out to launder — and
  named all **55** of this library's. Each now carries `as T`, which costs no
  floor (`as` has existed since 0.1.0, measured by the core on both processors)
  and restores the check, so the suite going green after the casts is the
  measurement that none was laundering a wrong type. ⚠️ **Closed is not
  impossible**: a program that ignores the warning can still carry an untyped
  value past a written type, which is now specified behaviour and so a hazard by
  `DEFECTS.md`'s own taxonomy. **Do not write an untyped expression into a
  written type here without a cast** — the warning will say so, and it is the
  thing that keeps this library at zero.
  ⚠️ **L-8 is CLOSED in 0.6.1**, verified against an expectation written down
  before the release: all eight duplicate shapes give [VAR-007]'s wording with
  a line and a caret, the nameless message is gone, both negative controls are
  unchanged, and `super`, `goto` and `finally`'s refusals locate too.
  ⚠️ **The count this library owed is 0, and the suite is the instrument** —
  the return-type check runs on every compile, so thirteen green units *are*
  the number. The 0-or-31 fork this file carried briefly **does not exist**:
  those 31 are typed by their initialisers, read by the checker, and correct.
  ⚠️ **It outlived the reply that produced it**, which is the argument for
  putting a finding in `DEFECTS.md` rather than inside a proposal — and
  re-scoping it twice is the argument for re-measuring one rather than quoting
  it.
- `REPORT-CONCURRENCY.md` answers the core's `PROPOSAL-CONCURRENCY.md` and
  **asks for nothing.** It agrees with that document's conclusion and corrects
  four of its supporting claims — chiefly that subprogram re-entry works today
  via `ParamStr (0)` and argv dispatch, and that the 27.6 s figure which
  deferred it is the interpreted start-up rather than the spawn cost, which
  measures 0.8 ms. ⚠️ **It stays live because its subject reopened on
  2026-12-11.** `PROPOSAL-CONCURRENCY.md` has since been **rejected**, which is
  what this report argued for — but the core's new `PROPOSAL-THREADS.md` asks
  for coroutines, virtual threads and carriers, and answers on its merits the
  one ground §5 of this report **conceded**: that a feature one processor of
  three has is not a feature of the language. Its answer is that all three
  processors are C programs over one runtime. So §5's *"a core coroutine would
  be an optimisation of something that already works"* is contested, by `prism`
  evidence this report did not have — nineteen fields of hand-written resume
  state, a 115-line `case` that only remembers which line comes next, and two
  hitches of 0.5 s and 4.2 s inside call trees no bookkeeping reaches.

- `NOTES-THREADS.md` is new on 2026-12-12 and carries the **consensus reached
  with the core** over its `PLAN-THREADS.md`: coroutines, virtual threads and
  carriers in three levels, with **`threads.a24` this library's** — `Thread`,
  `Spawn`, `Sleep`, `RunThreads`, `CriticalSection`, a `Gate` and the
  scheduler. ⚠️ **Nothing is built and nothing can be until the core's
  increment 3 lands**, coroutines being built-ins and a C stack switch.
  `Queue` is on that surface because the user named it on 2026-12-12 after
  `prism` asked; the core's plan had listed it as this library's to add, which
  ⚠️ **a design document has no standing to do** — it names no library's
  surface. It
  holds the agreed surface, the three constraints this library brought that the
  core did not have — the eight-argument cap putting set-then-use protocols in
  this C, the calls not documented thread-safe that cannot leave one carrier,
  and `Delay` blocking in C where a scheduler cannot see it — and §5, which is **two
  faults of this library's own to fix when `finally` ships**. ⚠️ **Those two
  are NOT in `DEFECTS.md`, deliberately**: that file's taxonomy is the
  language's, and these are this library's code being wrong. A raise between an
  open and a close leaks a handle against `fileffi.c`'s table of 32 — 16 for
  directories — in `ReadAll` and `Entries`; and not one of the four
  interactive examples guards its teardown, so a raise in an event loop leaves
  the terminal in raw mode, `crtffi.c` having no `atexit`. ⚠️ **Both are read
  from the source and NOT reproduced**, one because forcing the raise is
  awkward and the other because this harness has no tty — which is the same
  reason `crt`'s own tests cannot see it. `finally` is what fixes the shape of
  both, which is why they wait for it rather than being worked around now.
- ⚠️ **The core's two threads documents were read UNCOMMITTED from its working
  tree**, which is the thing this repository got burned by the day before. So
  `NOTES-THREADS.md` is written as *what this library agreed to* rather than as
  a citation, and says so at its top.

And `NOTES-REFLECTION.md`, which is notes rather than a proposal and holds one
open decision of its own: **the serializer**, the third of the three uses
`finished/PROPOSAL-REFLECTION.md` named and the only one unbuilt. It needs a
wire format and a consumer-owned name-to-type registry, and §5 there argues for
building a `tasks` unit first and letting its framing decide the format.
⚠️ **`PROPOSAL-THREADS.md` bears on that argument too**, since a `tasks` unit
over spawned programs and one over language threads would not frame a payload
the same way.

⚠️ **The reflection built-ins are current knowledge even though their proposal
is finished.** `Fields` [RT-031], `TypeOf` [RT-032], `Member` and `Invoke`
[RT-033], `New` and `SetMember` [RT-034] and `T.Accepts` [RT-035] shipped in
0.3.1; the unit over them is `reflect`, `Describe` and `SameContent`, library
v0.2.0. The `reflect` notes below carry the three things in it that were not
obvious, and `finished/PROPOSAL-REFLECTION.md` records the ask against what was
decided — including that this library's read-only boundary was reversed and
that it was wrong about it.

⚠️ **`fork` is hazardous in this library and the report says so.** The eight
shims hold 25 static objects, and a forked child inherits SDL handles, `FILE`
pointers, the saved termios mode and the `drand48` state — measured, parent and
child then produce identical random streams in silence. Any concurrency work
here spawns a **fresh program**, never forks.

## Status

| Unit | Members | Tests | Reference |
| --- | --- | --- | --- |
| `testing` | `AssertNear` | 9 | complete |
| `reflect` | `Describe`, `SameContent` — both `extension`, receiver `Any`, over `Fields`/`TypeOf`/`Member` [RT-031..RT-033]; a cycle guard in each, no C and no `uses` | 30 | complete |
| `math` | `Abs`, `Sqr`, `Min`, `Max`, `Odd`, `Frac`, `Pi` in Algol-24; `Sqrt`, `Exp`, `Ln`, `Sin`, `Cos`, `ArcTan` as `external` onto libm; `Int` and `Round` onto libm's `trunc`/`llrint` through `mathffi.c`, which Windows needs; `Trunc` exact over any finite Double via `mathffi.c`; `IsNaN`, `IsInfinite`, `NaN`, `Infinity` | 69 | complete |
| `random` | `Random`, `RandomInteger`, `RandomReal`, `Randomize`, `SetSeed`; `drand48` carried in `randomffi.c` rather than taken from libc, bit-identical and so portable, seeding via `randomffi.c` | 17 | complete |
| `graph` | `InitGraph`, `CloseGraph`, `Delay`, `GetMaxX`, `GetMaxY`, `GetAspectRatio`, `ScreenWidth`, `ScreenHeight`, `OutText`, `OutTextXY`, `InstallUserFont`; text mode: `Write`, `WriteLn` (variadic, shadowing the built-ins), `GotoXY`, `WhereX/Y`, `TextColor`, `TextBackground`, `Clear` (on both surface kinds, aliased `ClrScr` and `ClearViewPort`), `ClrEol`, `DelLine`, `InsLine`, `TextCols/Rows`, `TextMode` (logical 80×25 grid, any size, GPU-scaled), `HighVideo/LowVideo/NormVideo`, `Blink` (bit 24, on the language's `clock ()`), `SetBlinkRate`, `KeyPressed`, `ReadKey`, 24 key constants incl `KeyClose`; the `Window` and `ViewPort` surface classes, stacked by `Order` around the root grid, every method also a surface-first alias; `ViewPort.SetTextStyle` turns and magnifies free text, `TextWidth`/`TextHeight` measure it in the turn and size in force, `SetTextJustify` places it about a point, `SetBkColor` says what `Clear` returns a viewport to, `GetFillPattern`, `GetFillSettings` and `GetLineSettings` read the pens back, `GetImage`/`PutImage` lift and lay a rectangle of pixels with six put modes (`TransparentPut` being the library's own) and `ImageSize` prices one, `SetWriteMode` puts the pen in XOR so a figure drawn twice leaves no mark, `SetUserCharSize` scales text by a ratio either way, `GetTextSettings`/`GetViewSettings` and `GraphDefaults` complete the pen state, `SetAspectRatio` overrides the measured stretch, `SetPalette`/`GetPalette` rebind the sixteen names per surface (a color equal to one of them is a name, anything else a literal; `PutPixel` and `PutImage` bypass); the pen — `Line`, `LineTo`, `LineRel`, `Rectangle`, `PenTo`, `PenRel`, `GetX/Y`, `SetColor`, `GetColor`, `SetLineStyle` with five styles and any thickness, `Arc`, `Circle`, `Ellipse`, `DrawPoly`, `FillPoly` (scanline in Algol-24, spans in C), `SetFillStyle`/`SetFillPattern` with the thirteen fill patterns, `Bar`, `Bar3D`, `PieSlice`, `Sector`, `FillEllipse` (filled in C, the run being what C is for), `FloodFill` (a boundary fill, the one figure that reads the surface back) and its companion `GetPixel`, `GetArcCoords` answering an `ArcCoords` recorded by all six curve verbs; `CellWidth`/`CellHeight` and `Window.PixelLeft/PixelTop` place a ViewPort against a Window's cells, 16 CGA colors, `Transparent`; `graphffi.c` carries the hex decoder, cell stamper and scroller | 300 | complete |
| `crt` | `graph`'s text mode on a terminal: `InitCrt`, `CloseCrt`, `IsTerminal`, `TextCols/Rows` (the real terminal, following a resize), `Write`, `WriteLn` (variadic, shadowing the built-ins), `GotoXY`, `WhereX/Y`, `TextColor`, `TextBackground`, `HighVideo/LowVideo/NormVideo`, `Clear` (aliased `ClrScr`), `ClrEol`, `DelLine`, `InsLine`, `SetPalette`/`GetPalette`, `KeyPressed`, `ReadKey` with the same 23 key constants, the `Window` class stacked by `Order`, `MoveTo`, `Show`; the sixteen colors, `Transparent` and `Blink` declared a second time rather than shared; `crtffi.c` carries the tty and termios calls, the compositor, the escape transcoder and the nap that keeps `ReadKey` from spinning; the mouse through SGR reports, with the same `Event`, `SurfaceAt` and verbs `graph` has | 35 | complete |
| `sound` | `Sound`, `NoSound`, `SetVolume`, `SoundAvailable`; BASIC's `Play` with `Score` answering the notes without sounding them; `LoadSound`, `PlaySound`, `SoundLength`, `SoundPlaying`, `StopSounds`, `FreeSound`, `CloseSound`; `soundffi.c` is SDL2 audio -- a square wave mixed with up to sixteen decoded samples, WAV only | 14 | complete |
| `file` | whole-file: `ReadAll`, `WriteAll`, `AppendAll`, `ReadLines`, `WriteLines`, `Exists`, `IsDirectory`, `FileSize`, `Erase`, `Rename`, `CopyFile`; streaming: the `InFile` reader (`ReadLine`, `AtEnd`, `ReadBytes`) and the `OutFile` writer (`Write`, `WriteLine`, `WriteBytes`, `Flush`) with `AppendFile` inheriting it, each with `Position`, `Seek`, `Size` and an idempotent `Close`, no free-function aliases on any of them; `RecordFile` indexes fixed-width records by number — Turbo Pascal's `file of Record` with the width given rather than computed; directories through the `Directory` iterator and `Entries`, paths through `SplitPath` (answering a `PathParts`) and `FullPath`, which need no C at all; `fileffi.c` is C99 plus POSIX `dirent`, which mingw-w64 also ships — so it still cross-compiles for Windows | 45 | complete |
| `strings` | `Trim`, `Upper`, `Lower`, `Repeat`, `Split`, `Join`, `Delete`, `Insert`, `Replace` — every one an `extension`, so each may be written `Trim (S)` or `S.Trim ()`; `Join`'s receiver is a List rather than a String; ASCII-only case, `Delete` and `Insert` total over any index, no C at all | 48 | complete |
| `time` | `Now`, `UtcNow`, `At`, `UtcAt` answering a `DateTime` with `Text`; `UtcOffset`, `IsDaylightSaving`; `timeffi.c` is C89 `localtime_r`. `GetDate`/`GetTime`'s four `var` parameters become one returned object; `SetDate`/`SetTime` are absent, needing root | 9 | complete |
| `threads` | virtual threads over the 0.7.0 coroutines, with the scheduler here: the `Thread` class (`Execute`, `Start`, `Terminate`/`Terminated`, `WaitFor`, `Finished`, `Synchronize`, `Queue`), `Spawn`, `Sleep`, `RunThreads`, `CriticalSection` (`Enter`, `TryEnter`, `Leave`) and a manual-reset `Gate` (`Signal`, `Reset`, `WaitFor`); one carrier, so nothing blocks and everything that waits gives way; `threadsffi.c` was **one** function, a nap, and now also carries the OS carrier layer -- `here`, `can_run`, `start`, `done`, `join`, `which` over `Handoff` and `alg_carrier_call`, a 32-slot table claimed by compare-exchange, and a **carrier pool** -- `start`, `submit`, `ran`, `queued`, `stop`, `which` over a 256-handle ring behind a mutex and a condition variable whose wait is declared blocking -- and **interlocked cells** addressed by index, `new`/`free`/`read`/`add`/`claim`/`swap` over a table of 256, `claim` being a compare-exchange so a thread can be owned by exactly one carrier; with a private `Parcel` in the unit so that what is parked is a catcher and never a consumer's body. The carriers' public surface is **`Offload (Body) : Job`**, an `extension` so `Body.Offload ()` chains, with `Job.Finished`/`WaitFor`/`Failure` and `CarriersAvailable ()`; the body runs on the calling execution where a processor has no carriers, so a program is correct on all three | 64 | complete |
| `dos` | `DiskFree`, `DiskSize` by path rather than drive number and unbounded rather than `LongInt`; `GetEnv`, `HasEnv`, `Environment` answering a List, `EnvName`/`EnvValue`; `Exec` through `posix_spawn` with an argument List and **no shell**; `dosffi.c` is POSIX, not C99 | 14 | complete |
| `profiler` | `ProfileStart`, `ProfileStop`, `ProfileMark`, `ProfileWrite`, `ProfileReset` over the runtime's `alg_profile_*` entry points of 0.9.0, each answering True where it did something and False where the runtime has no profiler; `profilerffi.c` finds the five by name with `dlsym` and answers 0 where they are absent, so the unit loads on any release; `uses file`, for its tests to read a report back | 10 | complete |

The Tests column is the unit's own `test` blocks, 664 in all — counted with
`grep -c "^test '"`, every one being top-level and single-quoted. `threads`
added 34 of them on 2026-12-13, the last being the regression test for a
liveness bug of its own that v0.4.0 shipped — see `NOTES-THREADS.md` §5c.
⚠️ **Two rows had drifted and were corrected on 2026-12-12**: `file` read 40
against 43, `dos` read 13 against 14, and the total read 584. A count in this
table is cheap to re-derive and goes stale silently, so re-derive it rather
than reading it — the same shelf-life rule this file already carries for what
a formula ships. `./test.sh`
reports what `--test` can reach instead, imports included, so it prints 431
for `graph` (its 300, plus `math`'s 69, `file`'s 40, `dos`'s 13 and
`testing`'s 9) and 92 for `sound`. `graph` reaches `file` because
`InstallUserFont` reads its glyph file through it, and `dos` because that
same routine asks for `ALGOL24_LIB`.

⚠️ **`graph` reads a glyph file from `ALGOL24_LIB` when the working directory
has none, and that is why it now `uses dos`.** A package manager can install
`.a24` units where the compiler's own search finds them, but a glyph file is
read by the unit rather than resolved by the compiler, so the directory has to
be named. The working directory is still tried **first**, so nothing a program
already does changes meaning and a run with the variable unset behaves exactly
as before.

⚠️ **That is the library's second inter-unit dependency, and it moves the test
counts.** `graph` now reaches `dos` as well as `math`, `file` and `testing`, so
`--test graph.a24` reports 431 rather than 417. The `strings` discussion below
lists moving every `--test` count as a cost worth weighing; here it was paid
deliberately, for a capability a consumer can see rather than for tidier
internals.

⚠️ **`test.sh` exports `ALGOL24_LIB="$PWD"`, and the Homebrew wrapper used to
throw it away.** The test writes a probe font under a name the working
directory does not hold, so resolving it proves the second place was tried; a
run with the variable unset **skips** that one test rather than failing, which
is why `--test graph.a24` answers 431 either way.

⚠️ **But the wrapper set `ALGOL24_LIB` itself**, so until 2026-12-11 the test
wrote its probe font into `/opt/homebrew/Cellar/algol24/<version>/libexec/lib`
and erased it again, on every suite run. Measured: with `ALGOL24_LIB="$PWD"` in
the environment, a program run through the `PATH` `algc` saw the Cellar and one
run through the real binary saw this repository. It passed throughout and the
fallback it tests does work — but it was exercising the install rather than
this directory, and would fail for an unrelated reason on a root-owned
install. `test.sh` running the real binary fixes it as a side effect.

⚠️ **`graph` has a design document, `DESIGN.md`, and it governs.** The unit is
one world — celled text on a grid at Order 0, Canvas objects above and below
it — not Turbo Pascal's Crt/Graph split. Read it before adding any `graph`
method; a method that fights it is wrong until the document says otherwise.

⚠️ **Only `Show` and the verbs that WAIT present. No pen verb does, and that
changed in November 2026.** `Present` uploads the whole window texture to SDL,
clears and copies the renderer, and sorts the surface stack — so its cost is
the window's **area**, not the figure's. Every drawing verb used to call it,
which made a figure cost a full-window upload: measured at 900×900, `Line`
1.225 ms, `OutTextXY` 1.185 ms, `FillEllipse` 2.5 ms (two presents) and
`Rectangle` 4.82 ms, which is four `Line`s and so four uploads to draw four
edges. `PutPixel` alone never presented, and `PutPixel` alone had an accurate
doc comment — the reference already said drawing "is not visible until
something presents the stack; [`Show`] is that", for all of them.

So the model is now what the reference always claimed:

| | presents |
| --- | --- |
| `Show`, `InitGraph`, `TextMode` | **yes**, unconditionally |
| `ReadKey`, `KeyPressed`, `PollEvent`, `ReadEvent`, `Delay` | `PresentIfDue`, which throttles to 16 ms |
| the grid text verbs — `Write`, `WriteLn`, `Clear`, `ClrEol`, `DelLine`, `InsLine` | `PresentIfDue`, because the reference promises text appears |
| the pen and figure verbs — all 13 sites | **no** |

The same verbs after the change: `Line` 0.035 ms, `OutTextXY` 0.005 ms,
`Rectangle` 0.125 ms, `Bar` below the clock. `examples/stars.a24` went from
9.3 to **112 frames a second** compiled.

⚠️ **`Delay` presents, and that is what keeps animation loops working.** A loop
written `draw …; Delay (n)` has no `Show` in it and used to display only
because the pen verbs presented. A wait is the natural moment to show a frame,
which is why the four key and event verbs already did it; `Delay` is the fifth.
It is guarded on the window existing, being the one verb here useful before
`InitGraph`. A program that draws and then neither waits nor calls `Show` shows
nothing — that is the documented contract, but it is a real behavior change.

`graph` notes: SDL2 comes from Homebrew (`brew install sdl2`) and is reached
through wrappers in `graphffi.c` rather than declared, so nothing names SDL's
own file and an SDL installed elsewhere needs no substituting — `build.sh` asks
`sdl2-config`. `./test.sh` and `./check-reference.py` set `SDL_VIDEODRIVER=dummy`
so tests and examples open no real windows; running `algc --test graph.a24`
directly uses the real display, which is harmless and occasionally worth
watching. On macOS, fullscreen keeps the menu bar, so a fullscreen window is
the desktop's width but short of its height — `GetMaxX`/`GetMaxY` report the
window that actually opened. Text draws through glyph files —
`graphfont.hex` (antialiased, with emoji) is the default and `romfont.hex` the
1-bit alternative; both resolve against the working directory, and
`InstallUserFont` selects any other. A unit-defined `WriteLn` **replaces** the
built-in rather than overloading it, which is why the text routines are
`OutText`/`OutTextXY` and not a window-bound `WriteLn`. `graphffi.c` carries the hex
decoder, the grid's cell stamper and its scroller — transcoding and blitting,
not logic; the unit says which glyph, what mode, what ink, where. The stamper
exists because a full 80×25 screen is 2,000 cells and the interpreted blend
loop (~18 ms/glyph) would have taken half a minute per screenful; with it a
whole IDE screen paints in ~0.4 s interpreted. Free text (`OutTextXY`) still
blends in Algol-24. The screen is 1-based, cells and pixels
alike — `(1, 1)` is home, `GotoXY (TextCols (), TextRows ())` the far corner,
`GetMaxX ()` the width itself — while the language's strings stay 0-based;
the seam is `Text[Col - 1]`, at the memory boundary. `examples/ide.a24` is
the acceptance piece — the Turbo C++ screen rebuilt from the vocabulary.

⚠️ **`file` owns its primitive rather than using the core's `TextFile`.**
That class exists for the compiler and is being pared to what the compiler
needs; the library reads exactly one file -- a glyph file, in
`InstallUserFont` -- and now does it through `file`. Nothing in the core is
needed for file I/O: C can take a path as a String and answer a count, which
is all `fileffi.c` uses.

⚠️ **`time` and `dos` split Turbo Pascal's `Dos` unit, and four of its members
are gone deliberately.** `SetDate` and `SetTime` need root on every system this
runs on, so their honest doc comment would read "raises unless you are root".
`GetCBreak` and `SetCBreak` controlled a DOS flag with no equivalent -- the
question they really asked, whether Ctrl-C interrupts the program or arrives as
a key, is termios' `ISIG` and so `crt`'s business if it is anyone's. The
calendar went to `time` because it is its own subject; `dos` keeps what the host
offers beyond files. `finished/PROPOSAL-BITWISE-OPERATORS.md` records the rest of that
analysis.

`time` notes: the gap is the **time zone**, not the arithmetic -- leap years are
a closed rule a program could hand-roll, and the zone lives in the host's
database and changes by legislation. So `UtcOffset` takes a moment rather than
answering a constant, a zone observing daylight saving having two. The seven
calendar fields come back from **one** C call into a caller-owned Buffer, not
seven, or they could straddle a tick and report the hour from before midnight
with the minute from after. `timeffi.c` is C89 throughout, so this unit is as
portable as the C gets.

`dos` notes: ⚠️ **`Exec` does not go through a shell**, which is the whole
point of it taking a `List` rather than a command line -- an argument holding a
space, a quote or a semicolon arrives whole and cannot become syntax. The cost
is that there is no `PATH` search, no globbing and no redirection, so `Path`
must be `'/bin/echo'` and not `'echo'`. The argument vector is built in C one
argument per call rather than packed here, because packing needs a separator
and no byte is safe: an argument may hold any byte but NUL, and NUL cannot
cross the boundary inside a String. A status above 255 is a signal, 128 plus
its number, which is unambiguous because an exit code cannot reach that far.
`dosffi.c` is **POSIX rather than C99** -- `statvfs` and `posix_spawn` -- so
unlike `file` it does not build anywhere; Windows would need
`GetDiskFreeSpaceEx` and `CreateProcess` behind the same three functions.

⚠️ **The floor is SPLIT as of library v0.2.0, and saying only one number gets
it wrong.** `reflect` calls the reflection built-ins and nothing else does, so:

| | needs |
| --- | --- |
| a consumer of `threads` | **0.7.0**, and **0.8.1** for anything on a carrier — **0.8.10** or later recommended for `Offload` |
| a consumer of `file` or `graph` | **0.6.0** |
| a consumer of `profiler` | **0.6.0** to load, since it `uses file`; **0.9.0** for there to be a profiler |
| a consumer of `reflect` | **0.3.1** |
| any other unit | **0.1.6** |
| `./test.sh`, which runs every unit | **0.7.0** |

⚠️ **`file` and `graph` moved to 0.6.0 on 2026-12-12, and it was a deliberate
purchase rather than a drift.** `file.a24` uses `finally` [STM-025] — in
`ReadAll` and `Entries`, where the handle was closed on the normal path only
and a raise between the open and the close leaked one of `fileffi.c`'s 32
(16 for directories) — and `graph` inherits the floor because it `uses file`.
Nothing else does.

⚠️ **The test applied was this file's own, and it refused two of the four
candidates.** A floor is worth paying for a **consumer-visible** benefit, which
a leaked handle is; it is not worth paying for tidier internals, which is what
`finished/PLAN-STRINGS.md` settled when it declined `uses strings` inside
`graph`. So `graph.a24`'s 26 `StampTarget` set-and-restore pairs and
`crt.a24`'s 42 `InitCrt` test sites were **left alone** — both are `finally`'s
natural shape and neither buys a consumer anything. The four interactive
examples were fixed and cost **nothing**, examples being imported by nobody.

`strings` set the first floor at 0.1.5, being the first unit to use
`extension` [FUN-015] which 0.1.4 cannot parse. 0.1.6 raised it:
`Str (X, Decimals)`, the bitwise operators and `Buffer.PutDouble` all appear
in units and in `REFERENCE.md` examples. 0.3.1 is where `Fields`, `TypeOf`,
`Member` and `SetMember` exist at all — the four `reflect` uses. It does
**not** use `New`, so L-6 never applied to it, and claiming 0.3.2 on its
account would be wrong.

⚠️ **FOR `Offload`, RECOMMEND 0.8.10 OR LATER, WITH LIBRARY v0.5.3.** 0.8.10,
0.8.11 and 0.8.12 were verified from the tap by every instrument here, and
`./carriers.sh` itself needs 0.8.12. In every release before 0.8.10 a carrier
can answer the **wrong `Length`** for a non-ASCII text another carrier made, with
no error: compiled on 0.8.8, `testdata/texts.a24` gets 9,236 of 160,000 wrong on
every run. The same release gives back the memory of carriers that have ended and
collects with up to four threads; neither has been measured here.

⚠️ **The recommendation before that was 0.8.8 with v0.5.3.** Library v0.5.2 and every earlier pool can **stop a program for good** when
work is handed to idle carriers during a collection (`NOTES-THREADS.md` §5, Fault
9). Before 0.8.8 a carrier that ended during a collection could do the same,
carriers on the machine shared one `carrier var`, and collections grew slower the
longer a program ran; 0.8.6 and earlier also read an ended carrier's freed
`carrier var`. ⚠️ **The suite passed on all of it.** `carriers.sh` holds the
programs that do not.

⚠️ **The recommendation before that was 0.8.6 with v0.5.2.** On 0.8.5 the machine crashes
when a body with more than 256 constants runs beside carriers (`DEFECTS.md` L-17)
and an overflow on a carrier ends a compiled program without a word (L-18).
Library v0.5.0 does not keep carriers apart in a section, and **v0.5.1 is not to
be used**: an overflow while entering one section stops them all. ⚠️ **0.8.5 had
passed every instrument here with L-17 in it**, because every carrier test here
is small. `prism`'s real program found it.

⚠️ **And before that, 0.8.5 — WHICH THIS PARAGRAPH CALLED "THE RELEASE
AFTER 0.8.4" UNTIL IT WAS ON THE TAP AND MEASURED.** Named on 2026-12-15 once the
tapped build passed every instrument here: fourteen units on both processors,
both compiled configurations, four sanitizer runs at 0 races, and L-14's own
instruments, with L-14, L-15 and L-16 closed against it. 0.8.5 bundles library
**v0.5.0**, which is the release `Offload` first shipped in.
⚠️ **What follows is kept as written, because the discipline in it is the
point:** The floor for anything on a carrier
is **0.8.1**, where the leave-side deadlock closed and carriers work at all. But
the tapped **0.8.4** carries two carrier defects whose fixes are, as of library
v0.5.0, only in the core's staged builds: `DEFECTS.md` **L-15**, under which
**compiled** carrier code evaluates `and` and `or` through a shared static and
answers wrongly — `100 < 10 and 1 < 10` measured true by the core — and **L-16**,
a race on the handoff table that affects the machine too. Both verified fixed
here against staged `v0.8.5-dev.3`, commit `334dd13`. ⚠️ **So on 0.8.4 `Offload`
is correct interpreted, where the tree walker runs every body on the caller, and
subject to both defects on the machine and compiled.** This paragraph names the
release when one exists to check against `git tag`, not before — this file has
named a release that never existed once already.

⚠️ **0.7.4 is what to recommend to anyone using `threads`, and for the VM it
is closer to a requirement than advice.** 0.7.1 is where L-9 and L-10 close and
where a coroutine gets a full stack (H-4), 0.7.2 is where L-12 closes, so a
consumer may declare a class inside a body and still compile, 0.7.3 gave the
VM's C dispatch loop the safe point it had never had, and **0.7.4 is where L-11
actually closes**. The floor stays **0.7.0**, which is where coroutines exist at
all — but ⚠️ **this unit is not usable under `algvm` below 0.7.4**, so the floor
and the VM claim are different numbers and saying only one of them gets it
wrong.

⚠️ **0.3.2 is still what to recommend to anyone using `reflect`**, for a
reason outside the unit: before it, the extension-versus-member warning went
to **stdout** (L-4), so a consumer whose class had a clashing member name got
a line added to their own program's output. Advice, not a floor.

The twelve units other than `reflect` are verified working on **0.2.4**,
**0.3.0**, **0.3.1**, **0.3.2**, **0.4.1**, **0.6.0**, **0.6.1**, **0.7.0**,
**0.7.1**, **0.7.2**, **0.7.3**, **0.7.4**, **0.7.7**, **0.8.0**, **0.8.1**, **0.8.2**, **0.8.3**, **0.8.4**, **0.8.5**, **0.8.6**, **0.8.7**, **0.8.8**, **0.8.10**, **0.8.11** and **0.8.12**, which is current (0.8.9 was never run here) — 0.3.0 unified
Char and String equality and broke nothing here, because this library had
worked around the seam at 44 sites rather than being bitten by it a fifth time;
0.3.1 added reflection; 0.3.2 closed **L-4, L-5 and L-6**, emptying
`DEFECTS.md`'s open list for the first time; and 0.4.1 carried the Linux
linking half, the working-directory shim search and the bare-named `external`.
`reflect` has been run on **0.3.2 and 0.4.1**; its 0.3.1 floor is still read
off what it calls rather than measured, no older compiler being installed here,
so that number is a claim about the built-ins' release and not a test result.

⚠️ **0.4.1 is the first release where the WHOLE library has been run on all
three processors.** Checked 2026-11-14: `./test.sh` green under `algc` and
byte-identical to its 0.3.2 run, and every one of the thirteen units green
under `algvm` as well. Before this the VM could not run anything with a shim
symbol newer than its bundled snapshot, so "all three" had never been true of
more than the units with no C. The three closed defects were re-checked on
0.4.1 and remain closed.

⚠️ **0.7.0 brought coroutines and broke nothing here, which was checked
rather than assumed.** The shims were rebuilt against it first, and the twelve
pre-existing units' results were unchanged from their 0.6.1 run. With `threads`
added the suite reads **fourteen units, 0 failures**,
`reference: 127 examples run, 0 wrong` and
`example: 24 lines, identical interpreted and both ways compiled`.

What 0.7.0 *cost* is two defects found by using it — `DEFECTS.md` **L-9** and
**L-10**, one in each direction, the interpreter the outlier in the first and
the VM in the second. ⚠️ **Both are CLOSED in 0.7.1 and both were verified
here**, L-9 on its own three-line reproduction and L-10 on the file
`algol24-vm` 0.7.1 bundles, which is `threads.a24` exactly as v0.4.0 ships it:
33 of 33 under `algvm`, 20 runs out of 20, where 0.7.0 failed four.
⚠️ **L-10 turned out to be TWO defects and this file's summary of it named
one** — the second, found by the core running *this library's suite* against
the machine, is that a class declared in a body was not boxed, which is what
the last two failures were really reporting. A consumer's tests found what
eleven of the core's own gates did not.

**H-4's sting is closed in 0.7.1 too**, and the figure this file carried is
retired: a coroutine now gets as much stack as the main execution — swept
interpreted, both survive 900 frames and both overflow at 1500, where it was
119 against 964 — and a runaway recursion flushes its output and reports
`Uncaught: The call stack overflowed.` with exit 70 on all three. ⚠️ **The
property is portable where the number is not**, each platform matching its own
main thread, so a thread body may recurse as deeply as the program that started
it and that is the part to design against. An overflow is still **fatal and
uncatchable**, so `reflect`'s cycle guard stays load-bearing.

⚠️ **`threads` IS CLAIMED ON THREE PROCESSORS AS OF 0.7.4, AND THE REASON IT
COULD NOT BE CHANGED FOUR TIMES IN ONE DAY.** L-10 closing did not settle it;
`DEFECTS.md` **L-11** did the opposite; L-11's own account was rewritten twice;
0.7.3 reported it closed and was wrong, the suite going green because a default
moved clear of the fault; and **0.7.4 closed it for the right reason** — a raw
coroutine pointer compared by identity, left dangling by a raise through a
close, so the next coroutine at that address was told it could not yield while
closing.

⚠️ **THE CLAIM IS 0.7.4's AND NOT THE FLOOR's.** On 0.7.0 through 0.7.3 this
unit is red under `algvm`, or green by luck. The floor stays **0.7.0**, which is
where coroutines exist at all, so a consumer on the floor should not be told the
VM works.

**What the claim rests on**, from the installed 0.7.4 keg, against `threads.a24`
exactly as v0.4.1 ships it: the collection-interval sweep clean at fourteen
points, 20 runs each, with the perturbation that used to fail 100 of 100 clean
at every one of them; four more added-declaration shapes clean; a second sitting
clean; the suite compiled and 40 of 40; the whole suite green under
`ALGOL24_PROCESSOR=algvm ./test.sh`. One red in about 1,150 runs, and it is this
library's own — a 10 ms wall-clock budget in `Sleep Of Zero …`, which is a claim
about the processor's speed and misfires only in a diagnostic configuration
fifty times slow. `NOTES-THREADS.md` §5 carries it.

⚠️ **RE-RUN ON 0.7.7, WHICH MOVED THE COLLECTOR, AND THE CLAIM HOLDS.** That
release gave each carrier its own arena block, registry segment, free lists,
text heap and caches — the subsystem L-11 lived in — so a default-interval
suite would have been the 0.7.3 mistake exactly. Swept instead: fourteen
intervals × 20 runs × the shipped file and the perturbation × **both dispatch
loops** — **1,120 runs, 0 failed** — with the red control 20 of 20 red and its
red **read** rather than counted, the output naming the assertion that was
inverted. The whole suite is green on both processors at 0.7.7, 14 units,
`reference: 127 examples run, 0 wrong`. ⚠️ **0.7.5 and 0.7.6 were never
installed here and are not claimed** — the Cellar went from 0.7.4 to 0.7.7, and
0.7.6 is a release the core itself found had shipped the carrier primitives
with the switch off. ⚠️ **Fault 4 did not fire in these 1,120 runs and is NOT
fixed by that** — it is a wall-clock budget, and 0.7.7 at interval 1 runs about
1.8 s where the configuration that caught it ran 8.4 s, so the window merely got
harder to hit. A fault that stops reproducing because the machine got faster has
not been closed.

⚠️ **THE SWEEP THAT FINDS A SCHEDULE-SENSITIVE DEFECT IS THE SWEEP THAT MUST
CONFIRM ITS FIX.** 0.7.3 was verified at the default interval only — the one
measurement that could not see what was left — and that is the whole of how a
wrong close got out. Where a fault has been shown to move with the allocation
schedule, a green at one schedule is not evidence, and **a second sitting is
part of the check**, a point's verdict having proved deterministic within a
sitting and not between sittings.

⚠️ **THE COMPILED CLAIM FOR `threads` GOT WIDER, WHICH IS RARE.** For a few
hours this file was going to have to say the opposite: `DEFECTS.md` **L-12**,
the core's DEF-41, made a class declared inside a body `Undefined variable`
under the C back end, and this unit declares six of them inside test blocks, so
its suite could not be compiled at all. ⚠️ **L-12 is CLOSED in 0.7.2**, and the
verification was to compile the very thing that could not be — `All 34 tests
passed` from a compiled binary of the suite, with no warnings. So `threads` is
green on the interpreter **and** compiled, suite included.
⚠️ **Compiling a unit's SUITE and compiling a CONSUMER of it are still
different claims**, and until 0.7.2 only the second had ever been run here — a
consumer with its `Thread` subclass at the top level agrees on all three
processors, which is what the claim rested on while L-12 was open.

`strings` notes: it is the second unit after `testing` with no `*ffi.c`, and
`reflect` is now the third — the three that are portable as written, with
nothing for a per-platform build to rewrite. ⚠️ **`Upper` and `Lower` delegate
to the core's `ToUpper`/`ToLower` [RT-025] and must not be reimplemented** -- they were, at
first, because nobody checked the built-in table before adding them, and two
of the unit's nine methods were a duplicate of the core for a while. A test
now asserts they agree with the core routines so they cannot drift. They exist
only for the extension spelling, `S.Upper ()` composing in a chain where
`ToUpper (S)` would not. The ASCII-only limit is the core's decision, not this
unit's.

⚠️ **`Pos` takes a start index**, which `Split` and `Replace` use to scan in
one pass. They re-sliced the remainder with `Copy` at first -- quadratic in
the length, and a fresh string per separator. Check the specification's
built-in table before writing a loop that walks a string. `Repeat` takes a `String` and a Char is
accepted where one is declared, which is what makes `Repeat ('-', 40)` the
call it exists for. `Split` keeps the empty pieces, which is what makes
`Join (Split (S, By), By)` answer `S` for every input — a test asserts the
round trip. `Delete` and `Insert` exist because the obvious composition is
**not** total: `Copy` clamps an over-long count but *raises* on a start past
the end, so `Copy (S, 0, From) + Copy (S, From + Count, Length (S))` fails on
exactly the common "cut to the end with a generous count" call. `Replace`
changes every occurrence and never rescans what it wrote, so
`Replace ('aa', 'a', 'aa')` terminates rather than looping. `Insert`'s argument
order is **not** Turbo Pascal's — the string inserted into comes first, because
an extension's receiver must. The private whitespace helper uses the language's `private`
[MOD-006], which no other unit here does yet; `crt`'s `ByteAt` says "private
to this unit" in a comment and is in fact exported.

`reflect` notes: two extensions, `Describe` and `SameContent`, over the 0.3.1
reflection built-ins. Three things in it were not obvious and should not be
re-derived:

- ⚠️ **There is no built-in "is this an instance?" and it cannot be derived
  from `TypeOf`.** A built-in type value reports `Parent`, `Fields` and
  `Methods` *identically* to a class with no fields — all `nil` or empty — so
  the two are indistinguishable that way, and `Fields (X).Length` fails for the
  same reason. The only separator is `ClassName`, which only an instance
  carries [CLS-008], so the unit's private `IsInstance` is a `try` around
  `Member (X, 'ClassName')`. An exception as a type test is unlovely and is the
  honest answer; measure before replacing it with anything cleverer.
- ⚠️ **`Member` only looks at an INSTANCE, and the limit is the receiver
  rather than the member.** On an instance it reaches everything the written
  form does, a declared field, a declared method as a bound value, a declared
  property, **and `ClassName`** — which the runtime provides rather than the
  class declaring it. On anything that is not an instance it finds nothing at
  all, even where written access works: `TypeOf (T).Parent` answers `Base`
  while `Member (TypeOf (T), 'Parent')` is `Undefined property 'Parent'.`, and
  `[1, 2].Length` is 2 while `Member ([1, 2], 'Length')` is undefined. All six
  of a class value's members [RT-032] and both of a collection's [COL-003]
  behave that way. So the unit reads `TypeOf (X).Name` with written access and
  detects a collection by that name rather than by probing.
  ⚠️ **This is also the real reason `IsInstance` works**: not that `ClassName`
  is special, but that `Member` fails on every non-instance, so asking for a
  name every instance is guaranteed to have is a test of the receiver. It is
  consistent with the specification rather than against it — [RT-033] frames
  its promise as "the diagnostic for a name **the class** has not got", and a
  class value and a collection have no class [TYP-009].
- ⚠️ **Both routines carry a cycle guard, and it is load-bearing rather than
  defensive.** An unguarded recursive walk over two instances that point at
  each other ends the process with **SIGSEGV and an empty stdout** —
  `DEFECTS.md` H-4. Five tests pin it, because every natural fixture is acyclic
  and an unguarded walker would pass a whole suite.

The naming was decided after 0.3.2 and not before: on 0.3.1 an extension whose
name a consumer also used as a member printed a warning on that consumer's
**stdout** (L-4), which ruled out `Describe` outright. With L-4 closed the
warning goes to stderr, so the names could be chosen for how they read.
⚠️ **`SameContent` is deliberately NOT `Equals`** — `=` already means identity
on instances, which is exactly why the hand-written walks existed, and two
spellings that disagree on the same values would be worse than no routine at
all. Six names remain genuinely unavailable: `Name`, `Parent`, `Fields`,
`Methods`, `Properties` and `Accepts` are members of a class *value* [RT-032],
so an extension of one could not be called on a class.

⚠️ **The units do not `uses strings`, and that is decided rather than
pending.** Adopting it inside `graph`, `crt` or `sound` would tidy their
internals and buy their consumers nothing — extension visibility is per-file
and non-transitive [MOD-015], so a unit importing `strings` does not pass
`S.Trim ()` to anyone importing *it* — while adding an inter-unit dependency
that moves every `--test` count. Three things would reopen it: a
consumer-visible benefit, a reason the dependency earns its cost, or a unit
whose own code cannot be stated clearly without it. Tidier internals alone is
not one of them, so do not make that change as cleanup. `finished/PLAN-STRINGS.md`
carries the reasoning.

⚠️ **`alg_` is the runtime's prefix, and a common noun after it will
collide.** `fileffi.c` first used `alg_file_exists`, which the compiler's own
runtime already defines. A shared library hides such a clash -- the
interpreter resolves ours first -- so it appeared only in
`examples/build.sh --static`, where everything is linked into one executable.
That build is the last thing `./test.sh` runs, and it is the only check that
would have caught it. Library C is now `alg_libfile_*`; name new C so that it
cannot be anything but ours.

⚠️ **No foreign function here may answer a pointer.** A `String` returned from
C **borrows** the bytes rather than copying them, so a C function that reuses
its buffer corrupts a String still in hand -- silently. `fileffi.c` fills a
caller-owned Buffer and answers a count instead. `DEFECTS.md` H-2 has the
measurement. Going the other way is safe: a String passed *into* C is read
during the call and not kept.

⚠️ **`stat` is not a file's size for anything but a regular file holding
still, and `ReadAll` learned that the hard way.** It answers the bytes
currently **buffered** for a pipe, zero for most character devices, and a
stale figure for a file that grows between the size call and the read. The
first version of `ReadAll` sized a Buffer from it and read once, so a megabyte
piped in came back as 65536 bytes -- one pipe buffer -- **reported as
success**, which is the worst shape a fault can take. Reproduction:

```console
$ yes abcdefghijklmnopqrstuvwxyz | head -c 1048576 | algc big.a24
read 65536 of 1048576 bytes          # before
read 1048576 of 1048576 bytes        # after
```

`ReadAll` now holds a handle **internally** and reads to end of file, growing
its buffer -- `fileffi.c` gained `alg_libfile_open`, `read_into` and `close`
for it. A caller still sees no handle.

⚠️ **The pipe case is not unit-testable and the tests do not pretend to cover
it.** A pipe needs a second process writing to it, so the two regression tests
drive the growth loop with large regular files instead -- and **the buggy
version would have passed both**, `stat` being accurate for exactly that case.
The pipe was verified by hand. Do not read those tests as a reproduction.

⚠️ **Whole files is a scope decision, not a principle**, and `file.a24` now
says so in the unit rather than only in a commit message -- where the
reasoning used to live, which is why it read as an assumption. The original
objection to streaming was that it "needs a way to hand back a line without
handing back a borrowed pointer"; that pattern is now used three times here
(`ReadAll`, `dos.GetEnv`, `graph`'s SDL error reader), so the obstacle is
gone. Every other runtime makes the stream the primitive and the whole-file
read the sugar; this unit has it the other way round.
`finished/SKETCH-STREAMING.md` has the whole surface and **all five groups are
built**: the handle, reading, writing, `Position`/`Seek`/`Size`, and
`RecordFile` on top of them. Group 5 was `Buffer.PutDouble`, which this
library declined to implement itself so that the representation could be
specified -- it shipped in the core and is what lets a record hold a
balance.

⚠️ **The streaming classes have NO free-function aliases, and that breaks
the house convention deliberately.** Nearly every surface verb in `graph` and
`crt` has one -- `Line (V, …)` for `V.Line (…)` -- but both those units export
a free `Write` and `WriteLn` already, and a third would make a bare `Write`
ambiguous in the combinations worth writing. That is the `Delay` collision
that keeps a third copy out of `sound`, and it is why these are
`F.Write (…)` only. `WriteLine` is spelled out rather than `WriteLn` for the
same reason.

⚠️ **`InFile.ReadLine` and `ReadLines` must agree, and a test holds them
together.** Both take a carriage return before a newline as part of the
newline, treat a final line with no terminator as a line, and refuse to
invent an empty last line after a trailing one. The test asserts they answer
identically across five bodies plus the empty file, so neither can drift.

⚠️ **`Directory` is an iterator and `Entries` is the sugar, not the other way
round.** That is the `ReadAll` lesson applied before it could bite again:
`readdir` is itself incremental, so the incremental form is the primitive. A
directory with a hundred thousand entries needs no more memory than one.

⚠️ **`.` and `..` are skipped in the C, not by the caller.** Every caller
would filter them and the ones that forgot would recurse forever; Python's
`listdir` and Go's `ReadDir` make the same choice. The order is the
filesystem's -- not sorted, not stable between runs -- and the doc comment
says so rather than letting someone discover it.

⚠️ **`dirent.h` is the one thing in `fileffi.c` that is not plain C99**, and
it was checked before being put here rather than in `dos`: mingw-w64 ships a
`dirent` that wraps `FindFirstFile`, so the file still cross-compiles for
Windows. Had it not, directory reading would have belonged in `dos`, which is
POSIX already and claims nothing about portability.

⚠️ **`SplitPath`'s three parts concatenate back into the path**, for every
input, which is why `Dir` keeps its trailing separator and `Ext` its leading
dot. A test asserts the round trip over thirteen shapes. `FullPath` asks the
filesystem **nothing** -- no symlink resolution, no existence check -- which
is what makes it usable on a name a program is about to create.

**The Char-versus-String seam bit four times here, and 0.3.0 closed it.** The
last was a round-trip assertion over a list of paths that failed on `'/'`
alone; the code was right and the test was wrong. `Str ('/')` is still in that
list and still correct, but it is no longer *necessary* — kept only so the
suite runs on 0.1.6.

⚠️ **`InFile.Position` is where the CALLER is, not where the handle is.** A
reader buys 65536 bytes at a time, so the handle runs ahead by whatever is
still in its window; `Position` subtracts that, and `Seek` throws the window
away. Reporting the handle's own figure would be wrong by up to a window --
which on a small file is wrong by the whole file. A test pins it.

⚠️ **`AppendFile.Seek` is refused, not ignored.** A file opened for appending
writes at the end whatever its position says, so a `Seek` would appear to work
and change nothing. That is the operating system's rule and the override exists
to stop it reading as this unit's bug.

⚠️ **`RecordFile` takes its width as an argument because there is no
`sizeof`.** Turbo Pascal's `Seek (F, 5)` worked because the compiler knew the
record's size; a class instance here is a reference with no byte layout, so the
caller states the width and owns the field layout -- a `Buffer` is the record.
Pascal's `string[30]` was already a fixed-width field a programmer chose, so
this is less of a concession than it looks. It opens read-write without
emptying (`ModeUpdate`, falling back to `ModeCreate`), which is the one thing
`Reset`, `Rewrite` and `Append` cannot do between them and the reason
`alg_libfile_open` grew two modes.

⚠️ **`RecordFile.Read` has two forms on purpose.** `Read (N)` answers a fresh
Buffer and reads better; `Read (N, Into)` fills the caller's and allocates
nothing, which is what a walk over thousands of records needs. Distinct
arities, so they settle statically. A test asserts the two answer the same
bytes.

⚠️ **A class gets ONE reference entry, with its members in the Declaration
block** -- not an entry per method. That is the specification's own convention
([RT-024] documents the whole of `TextFile` in one rule with a member table)
and `REFERENCE.md`'s own precedent in `## ArcCoords`. A first attempt here
used dotted headings, `## OutFile.Write` and the rest, which was wrong on both
counts. The constructor is written under the class's own name --
`constructor InFile (Path : String)` -- again following `ArcCoords`.

⚠️ **`ReadAll` reads through `InFile`**, so the whole-file calls really are
the convenience layer and not the foundation. That needed `ReadBytes` to take
an **offset**: it fills a caller's buffer at a position, which is what lets
`ReadAll` grow one buffer across several reads. Without the offset the two
would have had a grow loop each, and the layering would have been a claim
rather than a fact. The pipe reproduction still answers 1048576 of 1048576
through the new path.

⚠️ **A Buffer must be sized exactly to become Text.** `Buffer.Text` refuses a
buffer holding a zero byte, so a buffer larger than its contents fails on its
own trailing zeros rather than answering a truncated String. That is why
`ReadAll` asks `alg_file_size` first.

⚠️ **Sound is its own unit for a portability reason, and must stay there --
but the reason inverted in 0.1.5.** `soundffi.c` used to reach CoreAudio, a
macOS framework that exists nowhere else, so the unit could only ever have made
a noise on one operating system; it now plays through **SDL2**, which carries
audio on macOS, Linux, Windows and Android alike. The unit still stands apart,
and the argument is now the other way round: `crt` calls only POSIX -- termios,
ioctl, nanosleep -- and needs nothing installed, so folding the noise into it
would make a terminal program acquire SDL for the sake of a beep.
`SDL_INIT_AUDIO` opens no window and needs no display server, so `sound` asks
for a library and not a desktop. What the change cost is **file formats**: WAV
only, where CoreAudio read AIFF, CAF, MP3 and M4A through the system's codecs.
SDL2_mixer would buy those back at the price of a second dependency and is
deliberately not here. `Delay` is in `crt` and `graph` and deliberately **not**
in `sound`: a third
copy made a bare `Delay` ambiguous in the two combinations worth writing --
`graph` with `sound` is every game, `crt` with `sound` every console program
that beeps -- and taxing those with `graph.Delay` to serve a rarer case was the
wrong way round. `Play` times itself; a program timing raw tones by hand says
`uses crt`, whose `Delay` wants neither a terminal nor `InitCrt`.

⚠️ **Two units exporting one name is ambiguous at the call, not at the
`uses`.** `uses graph; uses sound;` loads fine and then answers `'Delay' is
ambiguous: graph or sound.` when the name is used. Qualifying works --
`graph.Delay (10)` -- but a name worth having in two units is usually a name
that should be in one.

`sound` notes: `ALG_SOUND=dummy` computes everything and plays nothing, which
`test.sh` and `check-reference.py` both set -- the same bargain
`SDL_VIDEODRIVER=dummy` strikes for `graph`. ⚠️ **Two tests FAIL without it
rather than skipping**, which is unlike `graph`'s `ALGOL24_LIB` test: run
`--test sound.a24` bare and `A Loaded Sound Reports Its Own Length` and
`A Silent Device Still Keeps Time` both fail, on a real audio device, under
every processor alike. That is not a fault and not VM-specific -- `algc` and
`algvm` fail the identical two -- but it reads like one when a unit is run
directly, so set the variable or expect them. Under it `Play` still takes
exactly as long and `LoadSound` still decodes, but `PlaySound` answers False,
there being no voice to start on a device that was never opened. `Score`
answers an MML string's notes without sounding them, which is what makes the
dialect testable. `build.sh` links `sdl2-config --cflags --libs` for
`soundffi.c` only, and `examples/build.sh --static` does the same -- a build
script may ask `sdl2-config` where SDL is, where `graph`'s own declarations
have to hardcode `/opt/homebrew/lib/libSDL2.dylib` because an `in` clause takes
a string literal.

⚠️ **`sound`'s test fixture is `beep.wav`, which this repository owns.** It
used to load `/System/Library/Sounds/Ping.aiff` -- both a format SDL2 cannot
read and a path only macOS has, so the test was itself a portability blocker.
`beep.wav` is 300 ms of 880 Hz at 22050 Hz in 16-bit mono, chosen so it is
**not** the mixer's float32 at 44100: loading it therefore exercises SDL's
conversion rather than a pass-through, and the test asserts the duration
survives resampling. ⚠️ **`check-reference.py` copies `.wav` as well as `.a24`
and `.hex`** into its work directory, or the `LoadSound` example cannot find
it.

⚠️ **A `--static` binary is NOT self-contained, and this file said otherwise
until 2026-11-14.** It claimed `examples/statistics.a24` "reaches neither
`graph` nor `sound`, so its own binary still needs only `libffi` and
`libSystem`." Measured, that binary needs four things:

```console
$ otool -L examples/build/statistics
  /usr/lib/libffi.dylib
  /usr/lib/libSystem.B.dylib
  /opt/homebrew/opt/sdl2-compat/lib/libSDL2-2.0.0.dylib
  /System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa
```

⚠️ **The reasoning was wrong, not just the figure.** Which units the *program*
reaches does not decide it: `--static` links `./*ffi.c` — **every shim in the
repository** — and passes `sdl2-config --cflags --libs` unconditionally. So
`soundffi.c` and `graphffi.c` come along whatever the program imports, and SDL
with them. `examples/README.md` carried the same claim under the words "this
is the mode to ship", which is the version that could cost somebody an
afternoon: the binary runs here only because Homebrew's SDL2 is installed, and
would fail to launch on a machine without it.

`examples/check.sh` passing proves the three runs agree, not that the artifact
travels — which is the part the old sentence got right.

⚠️ **`crt` duplicates `graph`'s constants deliberately, and must not be
refactored to share them.** `uses` is **not transitive**: a program saying
`uses crt` cannot see names a unit `crt` itself uses. Factoring the sixteen
colors and the keys into a shared unit would force every consumer to say
`uses` of that unit as well, merely to write `LightCyan` — breaking every
program, example and reference entry at once. One import for the thing you
actually want beats one definition.

`crt` notes: nothing is emitted unless standard output is a terminal, so a
piped run produces its own output and nothing else — which is also what makes
the unit testable with no tty, the same discipline `SDL_VIDEODRIVER=dummy`
gives `graph`. The screen composites in memory and paints by difference: a
frame that changes six cells sends six cells, and a frame that changes nothing
sends nothing. `alg_crt_paint` deliberately does **not** write; the unit
decides whether anything reaches the terminal, which is what lets a test paint
a screen and read the escapes back through `EscapeText ()`. Colors go out as
24-bit where `COLORTERM` says truecolor, and as the nearest of the 256-color
cube otherwise. `Blink` is the terminal's own cadence, so there is no
`SetBlinkRate`. `Alpha` is 0 or visible, a cell holding one character. `ReadKey` naps ten milliseconds between polls through `alg_crt_nap`, so waiting for a key is a wait rather than a spin -- `graph` delays through SDL and this unit has no SDL. ⚠️ **The language's `clock ()` answers SECONDS**, not milliseconds; reading it the other way makes every duration wrong by a thousand.
`examples/ide-crt.a24` is the acceptance piece — the same Turbo C++ screen on a
terminal. Not `examples/ide.a24` with a few lines changed, which this file used
to claim: the two share their three helpers (`Frame`, `MenuItem`, `StatusKey`)
and the whole celled half — menu bar, status line, framed windows stacked by
`Order`, and an event loop that moves one — and then necessarily part company,
because `crt` has no pixels. `ide.a24`'s two ViewPorts, the line-style panel
and the plotted graph with axes, have no counterpart here and `ide-crt.a24`
puts its own windows where they were. Ignoring comments the two differ in some
180 lines. What the port actually demonstrates is that the **text** vocabulary
is shared between the units closely enough to transfer almost verbatim, which
is the interesting half of the claim and survives stating it accurately.

⚠️ **`In` is a keyword and cannot be a variable.** `var In := Buffer (4);`
answers `Expect variable name.`, because `in` is the `for … in` and
membership operator -- so a reader's destination buffer is `Dst` and not `In`.
And `Length` is **text only**: a List wants `Seen.Length` [RT-003], where
`Length (Seen)` answers `Length expects text; use .Length for a collection.`
Both cost a compile here.

⚠️ **Language points `crt` and `sound` learned the hard way**: it is
`Char (65)`, not `Chr`; `#0` is **not a Char**, so NUL cannot be a sentinel;
`List` has no `Remove`, so a queue keeps a head index; `Buffer` has `PutInt`/`GetInt` for words **and
indexes by byte** -- `B[4]` reads and `B[4] := 200` writes, which `graph`'s
key decoder uses and `crt`'s `ByteAt` predates (and `ByteAt` is now one shift
and one mask rather than the `div`/`mod` loop it was written as); `end` before `else` takes **no** semicolon,
where a simple statement before `else` takes one; **Lists and
Maps compare by identity, not by content** -- `AssertEqual` on two
equal-looking Lists always fails, so a comparison has to walk them; and the
**Char versus String seam** cost four bugs here before 0.3.0 closed it
(`sound`'s note table, `file`'s tests, `file`'s reference example, and a path
round-trip), always as `X = 'a'` silently answering False where `X` was a
String. ⚠️ **That is fixed: they compare equal now, Map keys included.** The
two remain distinct *types* — only equality was unified.

`examples/piano.a24` is where `graph` and `sound` meet: one octave of keys,
Ode to Joy, each key lit as it sounds. It is a walk over what `Score` answers
and knows nothing about music itself, which is the point. Lighting a key is
two filled rectangles rather than a redraw -- a white key lights only below
where the black keys end, so it never has to repair a border or a neighbor.

⚠️ **The mouse is off until a program asks.** Turbo Vision always had it on
and owned the screen; a library's default should cost nothing. Off means a
key-reading program is untouched, nothing accumulates in a queue nobody
drains, and `crt` never sends tracking escapes a terminal would print as junk.
`ReadKey` still answers keys alone and discards mouse events it passes over,
so nothing written before the mouse existed changed meaning.

⚠️ **A mouse coordinate must be mapped back into the logical space.**
`graph` scales that space to the window, so SDL's window pixels need the
inverse -- `WindowToLogicalX` -- or every coordinate is wrong at any window
size but one to one, which reads as bad aim rather than as a bug. `crt` needs
no mapping, a terminal reporting cells already.

`examples/jukebox.a24` is where the mouse pays off: each tune title is a
ViewPort of its own, so identifying a click is `E.Surface = Titles[I]` rather
than arithmetic on coordinates, and the keyboard uses `E.LocalX`/`LocalY`
because it is one surface. Turbo Vision computed both by hand in `TView`.

⚠️ **The examples keep catching what the tests cannot.** The interactive IDE
found the escape-sequence race in `crt`'s key reader; the piano found the
`Delay` ambiguity; the jukebox found that `CloseGraph` was not resetting the
mouse. All three were correct against every test and wrong in use.

`examples/statistics.a24` is the worked application — built by
`examples/build.sh`, verified by `examples/check.sh`, explained in
`examples/README.md`. It is the only check that exercises the whole story rather
than one unit, so it is the one to run when anything about linking changes.

Build artifacts — `lib*ffi.so` and `examples/build/` — are generated and
should not be committed.
