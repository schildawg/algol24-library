# Notes: `threads.a24`, and the two faults `finally` closes on the way

**Status:** **BUILT, 2026-12-13**, and **shipped as library v0.4.0** the same
day. `threads.a24` exists with the whole of §3's surface, 34 tests, six
`REFERENCE.md` entries and one foreign function. §5a carries the 0.7.0
readiness check that preceded it, §5b what the building found, **§5c what
0.7.1 and 0.7.2 found in the hours after the release** — which is a real
liveness bug of this unit's own, now fixed, and `DEFECTS.md` **L-11** and
**L-12** in the language — and **§5d what 0.7.3 did to L-11**, which is to make
this unit green under `algvm` without closing the defect. L-10, which §5b and
this header blamed for the VM gap, is **closed**; **L-12 is closed too**, so
the suite compiles; and the VM gap outlived both, being the machine's own
collector, which 0.7.3 narrowed to a band of collection intervals the default
sits outside. **§5e has the end of it**: L-11 closed in **0.7.4** — a dangling coroutine
pointer compared by identity, never a collector — and `threads` **is** now
claimed on all three processors, on 0.7.4 and not on the floor. Written 2026-12-12 out of a consensus
reached with the core session the same day, against its `PLAN-THREADS.md` and `PROPOSAL-THREADS.md`
in the compiler project.

**Cite `5698b19`** — *"Threads: the proposal, and a design both consumers have
signed off (#45)"*, on `main` of the compiler project: 1,530 lines across
`PROPOSAL-THREADS.md` (868) and `PLAN-THREADS.md` (662), no code. Verified here
on 2026-12-12 — it is on `origin/main`, and the carrier contract states its
test at its own head.

⚠️ **THOSE TWO WERE UNCOMMITTED WHILE THIS WAS WRITTEN.** The record below
was built from the working-tree drafts across one day, with five notices
covering every move, and its sections were spot-checked against the first
commit of them rather than trusted from the drafts. ⚠️ **The branch commits
quoted below — `670f030` and `b1a088e` — are PROVENANCE AND NOT A DEPENDENCY,
which is the whole point of having waited for the merge.** PR #45 was
squash-merged and `threads-design` deleted, so measured here: `670f030` is
**not an ancestor of `origin/main`**, the branch is **gone from the remote**,
and both commits survive only through `refs/pull/45/head`, which points at
`b1a088e` with `670f030` as its parent — a GitHub-specific ref and a weaker
guarantee than a project's history. ⚠️ **A SHA on a branch is worth less
than a SHA in `main`, and this document depended on the difference.**

⚠️ **THAT SPOT-CHECK FOUND SOMETHING FIVE NOTICES HAD NOT, which is the
argument for citing a commit made concretely.** At `670f030` the carrier
contract stated the **coarse** axis in capitals at line 549 — *"the device
units stay on one"*, the version `prism` disproved — and the correction to
*"calls not documented thread-safe"* sat at line 598, forty-nine lines
downstream, so a reader who read the contract and stopped got the wrong rule.
A grep over the committed file returned **zero** hits in the contract and two
in the correction. Nothing short of reading it would have shown that.

Fixed by the core in **`b1a088e`**, where line 549 leads with the test and the
history of how the wording was reached stays at the end of the section — and
that is the version carried into `5698b19`. ⚠️ **The core chose a new commit
over an amend so the SHA this document cited would not be orphaned**, which
mattered for the day it took to merge and matters less now that the citation is
a `main` commit. §4's rule below needed no change, having been stated by its
test since `prism` corrected it.

⚠️ **THE SEQUENCING IS DECIDED, 2026-12-12: WAIT FOR A SHIPPED 0.7.0 —
WHICH SHIPPED ON 2026-12-13 AND IS VERIFIED IN §5a.** The
core offered to tag a prerelease carrying increment 3 so that this library's
build reports would land *in* 0.7.0 rather than chase it. **Declined by the
user**, and nothing is tagged. `threads.a24` is written against 0.7.0 once it
is released, which makes the bundled core-and-library release **0.8.0**.

⚠️ **The reason the offer was worth declining is this file's own standard.**
Every verification claim in `CLAUDE.md` is dated against a *released* version,
and a result measured against a prerelease cites something nobody else can
install and a number that can still change. The library would also have had to
hold one condition the offer did not settle — that the prerelease arrive as a
tool on `PATH` rather than a source build, since *"if you find yourself needing
to build the language, something has gone wrong with the arrangement."*
Waiting costs a release of latency and keeps the record honest with no marking
required.

⚠️ **INCREMENT 3 LANDED IN 0.7.0 ON 2026-12-13, THE DEPENDENCY WAS CHECKED,
AND THE UNIT IS NOW BUILT** — §5a is the readiness check and §5b is what
building it found. `threads.a24` rests on `Coroutine`, `Yield`
and the lazy walk, which are built-ins and a C stack switch. What this document holds is the agreed
surface, the three constraints this library brought that the core did not know,
and **two faults of this library's own** that are recorded here rather than in
`DEFECTS.md` because they are mine and not the language's — and that are listed
together because `finally` is what fixes the shape of both, and `finally` is the
core's increment 1.

⚠️ **A reply read from a working tree is not a decision**, which this
repository learned the expensive way the day before this was written —
`finished/PROPOSAL-SHIM-RESOLUTION.md` and `PROPOSAL-TYPE-PARAMETERS.md` each
cite a core reply that was never committed and no longer exists. So the
consensus below was recorded as **what this library agreed to** rather than as
a citation, and it stayed that way through five notices until the commit above
existed. If either document moves on the branch, or the merge changes a path,
this document is the older text.

---

## 1. What the three levels are each FOR

From the user, 2026-12-12, and worth having first because the division of
labour below reads as arbitrary without it. `prism` is the consumer and the
three levels answer three different things:

| level | what `prism` has today | what the level is for |
| --- | --- | --- |
| **1. coroutines** | a working single-threaded time slicer that keeps frames up while the world loads | **the slicer is getting tedious.** Not a missing capability — nineteen fields of hand-written resume state and a 115-line `case` doing a job the language could do |
| **2. virtual threads** | nothing | **the shape the user wanted for threading.** Included to make this a complete solution rather than to answer a measured need |
| **3. OS carriers** | nothing | **multiple cores, and offloading background tasks** — the only level that adds capability rather than expressing what is already possible |

⚠️ **THREE CONSEQUENCES, AND THEY SETTLE THINGS THAT LOOKED LIKE
PREFERENCES.**

- **Level 1 is replacing working code, so it has to be better and not merely
  possible.** A coroutine that cannot pause inside a deep call tree does not
  retire `prism`'s slicer; it only renames it. That is what makes §3's third
  test the acceptance criterion rather than a nicety.
- **Level 2's surface being durable is the POINT, not a convenience.** It is
  "the shape the user wanted", so a `Thread` that changed its members when
  carriers arrived would have failed at the thing it exists for. This is why
  the seam was worth arguing about and why the core's earlier draft — the
  scheduler moving into the runtime at level 3 — had to go.
- **§4's carrier contract fits `prism` exactly rather than limiting it.**
  Carriers are for *computation*, and `prism`'s background work is meshing and
  world-loading — computation. The four units that cannot leave one carrier
  are `graph`, `crt`, `sound` and `random`, none of which is what a background
  task does. So "carriers are for computation" costs this consumer nothing,
  which is worth knowing before anyone reads it as a concession.

## 2. The division, and the rule that produced it

The core's rule, in the user's words as the core relayed them: **a language
change is the core's; something the core itself uses is the core's; anything
else that can be done in the library should be.** With the corollary that
anything needing a keyword or a declaration form is the core's by definition,
since the core defines the grammar.

| | where |
| --- | --- |
| `finally`; the `for … in` variable rule | core — a keyword, and a language change |
| `Coroutine`, `Yield`, `Close`; `Next`/`Current` walked lazily | core — built-ins, and a C stack switch is unwritable here |
| **`Thread`, `Spawn`, `RunThreads`, `Sleep`; `CriticalSection`; the `Gate`; the scheduler** | **this library** |
| carriers, park/unpark, interlocked operations, per-carrier allocation, `threadvar` | core — unwritable in Algol-24, or a declaration form |

⚠️ **The surface is durable and this is not a staging post.** An earlier draft
of the core's proposal had the scheduler moving into the runtime at level 3,
which would have made this work throwaway. That was replaced: the core owes
primitives, this library owns the surface, and a program written to `Thread`
runs unchanged when carriers arrive — Loom's bargain.

### The seam this library objected to, and how it was settled

The plan's level-3 table gave the **shared runnable queue** to the core and
**the scheduler** to the library. ⚠️ **Those cannot be split that way: a
work-stealing scheduler IS a queue policy.** As written it read as "the policy
is the library's" and specified "the policy is the core's."

**Settled as (a), which the dividing rule forces rather than merely permits:**
the core owes **park, unpark and an interlocked compare-exchange reachable from
Algol-24**, and the queue above them is this library's — because a queue over
those primitives can be written in Algol-24, so by the rule it must be.

---

## 3. The surface agreed

| | |
| --- | --- |
| `Thread` | `Execute`, `Start`, `Terminate`/`Terminated`, `WaitFor`, `Finished`, `Synchronize`, `Queue` |
| free | `Spawn (Body)`, `Sleep (Ms)`, `RunThreads (Deadline)` |
| waiting | `CriticalSection` — `Enter`, `Leave`, `TryEnter` — and a `Gate` with `Signal`, `Reset`, `WaitFor (Ms)` |
| the scheduler | a queue of coroutines and a loop. `Start` makes the coroutine of `Execute` and queues it; `Finished` is its `Done`; `RunThreads` gives each runnable thread a turn until the deadline |

Free Pascal's `TThread` shape, named as this language names things. On one
carrier nothing blocks: everything that waits yields.

**`Queue (Method)` is Free Pascal's `TThread.Queue`, the asynchronous
counterpart of `Synchronize`**: hand the work to the main carrier and **keep
going** rather than block until it has run. `prism` asked for it on
2026-12-12, through the core, for throughput — blocking a meshing carrier
until the main thread's next frame throws away the parallelism the carrier
existed for — and its case is a mesh upload: build on a carrier, hand the
buffers over, carry on meshing. `Synchronize` stays right for anything that
needs an answer back. `Queue` is not a top-level name in any of the thirteen
units, checked.

⚠️ **It reached this surface by being NAMED, which is the whole of why it is
here.** The core's plan first listed it as this library's to add; on objection
it became *asked for, not agreed*, and the user named it on 2026-12-12 — "on
the surface if `prism` needs it", which `prism`'s own ask and its reason
answer. `CLAUDE.md` has the author naming the unit *and the methods within it*,
and the core put the general form better than this library did: **a design
document does not name a library's surface, and the core has no standing to.**
The boundary runs both ways, which is why it held — a peer cannot hand the core
authority its user has not given, so the core cannot hand this library any
either.

⚠️ **AND `Queue` IS NOT A NO-OP AT LEVEL 2 EITHER**, which matters for the
same reason `Synchronize` is not. With one carrier `Synchronize` runs the body
**now**; `Queue` runs it at the **next scheduler turn** and returns at once.
Those are different and observable on one carrier, so both members have honest
level-2 semantics and neither is a member that appears to work and does
nothing — the `AppendFile.Seek` rule, satisfied by both rather than excused
for either.

⚠️ **It is `Gate` and not `Event`, and the reason is the use rather than the
clash.** `graph.a24:2307` and `crt.a24:352` each declare a class `Event`
already, deliberately, because `uses` is not transitive. A third would be a
third. But [MOD-013] puts the refusal **on the use, not on the import** — so
the existing pair is legal and only a bare `Event` in a file importing both is
refused. What decides it is that consumers *write* this name:
`REFERENCE.md:2420` documents `constructor Event (Kind, Key, X, Y, …)`.
⚠️ **[MOD-017] is NOT the rule here** and the core's first draft cited it; that
rule is a top-level *subprogram* beating a class *member*, and every `Event` in
question is a class.

`Gate` over `Latch` because the thing has `Reset`: a latch is one-way in every
other language's vocabulary — Java's `CountDownLatch` opens once and stays
open — where this is manual-reset. You open a gate, you close it, threads wait
at it. `ThreadEvent` reads like a name that lost an argument.

⚠️ **`Synchronize` is NOT a no-op at level 2, and must not be written as one.**
With one carrier, running the body inline **is** the correct semantics; at
level 3 it becomes "hand it to the carrier that owns the main thread." So it
runs the body, and its doc comment says *correct here, load-bearing later*.
The rule it answers to is this library's own: `AppendFile.Seek` is **refused
rather than ignored**, because a member that appears to work and does nothing
is worse than one that refuses.

### The tests this unit owes

Four from the core's plan, and a fifth this library asked for:

1. a thread per item of a list, each seeing its own — which is what the
   `for … in` variable fix is for;
2. a section held across a `Yield` keeping a second thread out;
3. `WaitFor` raising what ended `Execute`;
4. `Sleep` in one thread not stopping the others;
5. ⚠️ **a `Gate` reset while a thread waits at it not losing the wakeup** —
   where every hand-rolled one goes wrong.
6. **`Queue` deferring and `Synchronize` not**: a `Queue`d body has not run
   when `Queue` returns and has run by the caller's next turn, where a
   `Synchronize`d one has run before `Synchronize` returns. That is the pair's
   whole difference on one carrier, and the test that stops `Queue` being
   written as an alias.

⚠️ **THE MECHANISM FOR THE THIRD TEST IS ALREADY MEASURED, BEFORE ANYTHING
WAS BUILT ON IT.** The core ran a standalone harness of the switch it will put
in the runtime, on AArch64, reported 2026-12-12 — four frames below the resume,
every `Yield` inside a function carrying **no** resume state and knowing
nothing about coroutines, each resume landing back inside the function that
suspended, and arithmetic over locals held across four suspensions coming out
right. So the shape §3's third test asks for works; what remains is to write
that test over the shipped built-ins rather than to discover whether it can
pass. ⚠️ **Measured before building on it, which is the order the laundering
attempt skipped** — the same rule as `DEFECTS.md`'s red-before-green one, moved
one step earlier.

⚠️ **AND THE ARCHITECTURE LIMIT IS THIS LIBRARY'S BUSINESS, because it is
deeper than the usual one.** `CLAUDE.md` already records that no unit has been
**run** on Linux and that Windows has been run once; coroutines add a layer
under that. The switch is **hand-written assembly** — not `swapcontext`, which
macOS marks "No longer supported" and which would put four deprecation
warnings into every user's `--compile` output, since that copies the runtime
into their build. The core can run **AArch64 only**; its Linux container is
aarch64 too. So on x86-64 and Windows the coroutine switch is covered by a
bottle build and a workflow rather than by anyone's measurement, and it says it
will name which of the three has actually run before claiming any works.

⚠️ **What that means for `threads.a24`:** its own tests exercise the
**surface**, and a green suite here says nothing about the switch underneath it
on an architecture nobody ran. Do not let this unit's passing tests become a
portability claim — the same discipline `CLAUDE.md` applies to the shims, where
compiling on Linux is recorded and *running* there is explicitly not claimed.
And `DEFECTS.md` **H-4** now records the one coroutine-specific behaviour
measured so far, a guard-page fault on stack overflow, with the same AArch64
caveat.

⚠️ **AND A THIRD IS THE ACCEPTANCE CRITERION, WHICH NOBODY HAS NAMED.** The
two below are about the **mechanism**; this one is about whether the mechanism
does the job it is for. Level 1 replaces working code — `prism`'s single-
threaded slicer already keeps frames up while the world loads — so a coroutine
that cannot give way from inside a deep call tree does not retire that slicer,
it renames it.

**The test: a coroutine that works to a deadline, yields from several frames
down a call tree it did not write, and resumes where it stopped.** Not a
generator yielding from its own loop, which `REPORT-CONCURRENCY.md` §5 already
measured working without any core change — the case that separates a coroutine
from a generator is a `Yield` **below** the `Resume`, which is why the design is
stackful. `prism`'s `MakeOrb` is 0.5 s in one frame and its mesher is nineteen
fields of resume state; the shape to prove is that neither needs either.

⚠️ **This is the one that decides whether increment 3 was worth building**,
and it is the only one of the three a consumer rather than a conformance case
can establish. It goes beside the other two on day one.

⚠️ **TWO OF THOSE COME FIRST, AND THE CORE ASKED FOR THEM BY NAME.** Having
been told this library waits for a shipped 0.7.0, it named the two things in
increment 3 that **its own plan marks as unmeasured** and that it cannot test
from its side, and asked for them on day one ahead of anything else here:

1. **`Close`'s unwind, exercised by a real section or gate** — a
   `CriticalSection` whose `Leave` sits in a `finally` inside a coroutine, and
   a `Gate` reset while a thread waits at it. The core can write conformance
   cases for the unwind's order and for handler-opacity; what it cannot write
   is a program that actually holds a lock across one. ⚠️ **The failure mode
   is a section held forever by a thread that no longer exists** — quiet until
   the whole scheduler stops. And its cases would be written by the same person
   who wrote the rule, against the reading that produced it; these would not.
2. **`Yield ()`'s answer at a call site reached from both sides** — `Delay`
   called from inside a thread and from the main program in one run, which is
   §4's argument and the thing nothing in the core exercises, no code in
   `compiler/` or `vm/` calling a waiting verb from two kinds of caller.

⚠️ **Why the order matters rather than just the coverage:** if these land
after 0.7.0 ships, a rule about unselectable control flow and a built-in's
return value are both frozen on a reading rather than a run, and changing
either afterwards changes what a program means rather than fixing it. So these
two are tests 1 and 2 of this unit, before the surface is filled in.

⚠️ **`threads.a24` imports nothing and has no C**, which makes it the fourth
unit portable as written after `testing`, `strings` and `reflect`, and means it
moves no `--test` count. Keep it that way.

---

## 4. The three constraints this library brought

All three were accepted into the core's plan.

### `graph.Delay` and `crt.Delay` block in C, and a scheduler cannot see them

`graph.a24:1234` calls `SDL_Delay`; `crt.a24:1227` calls `CrtNap`, a nanosleep.
Both present a frame first and both sit in every animation and event loop
anyone writes. Under level 2 either one stops **every** virtual thread, and
`threads.a24` exporting `Sleep` does not help, because the call already written
says `Delay`.

⚠️ **This cannot be fixed from `threads.a24`.** Making `graph` or `crt` depend
on it would force every `graph` consumer to say `uses threads` merely to draw,
and would make a bare `Delay` ambiguous between three units — the precedent
that already keeps `Delay` out of `sound`.

**The answer agreed, and it is one built-in rather than two:** `Yield ()`
becomes a **function answering whether it gave way** — true where there was a
resumer, false where there was none — so a caller asks by doing and needs no
second predicate. Both arities answer it, so `Yield (V)` does too.

⚠️ **The function form is not merely cheaper, it is the only correct one.**
The question is not *"is there a scheduler"* but *"am I, at this call site, on
something that can give way"* — and those differ in the case that matters:
`graph.Delay` is called from inside a thread **and** from the main program that
called `RunThreads`, in the same run. From a thread there is a resumer and it
must give way; from the main program there is none and it must nap. A global
predicate answers one thing for both.

So each `Delay` becomes:

```algol24
var Until := clock () + Ms / 1000.0;

if Yield () then while clock () < Until do Yield ();
else CrtNap (Ms);
```

⚠️ **`clock ()` ANSWERS SECONDS [RT-012], AND THE CORE'S OWN SNIPPET GOT THIS
WRONG BY A FACTOR OF A THOUSAND.** It read `Clock () + Ms`. The spelling is
lowercase and the unit is seconds as a Double; this library's tests show the
scale — `crt.a24:2738` asserts `clock () - Before < 0.05` for fifty
milliseconds, `sound.a24:731` asserts `>= 0.4` for four hundred. The trap is
already in `CLAUDE.md` in capitals because a unit here paid for it once.

⚠️ **Keep `Delay (0)`'s early exit BEFORE the `Yield ()`.** `graph.Delay`
presents and then returns on `Millis <= 0`, and it is a verb people call for
the present alone; putting the yield first would quietly make it a yield point.

#### The busy-wait, and why it needs no reservation after all

The shape above leaves a thread in `Delay` runnable, spending a scheduler turn
per pass to check its clock. For frame pacing that is the behavior wanted; for
a long sleep it is waste. The fix is a deadline riding on `Yield (V)`, with the
scheduler declining to resume a thread before the time it yielded.

This library asked for that reading to be **reserved** at `Yield (V)`, so
`graph.Delay` could write a bare Double and be understood.
⚠️ **The core declined, correctly, and the better answer is that no
reservation is needed.** `Yield (V)` sets `Current` and gives way;
**what a resumer makes of `Current` is the resumer's**, and the language
already has two readings of it — a `for … in` makes it the loop variable, and
this library's scheduler may read a Double as *do not resume me before this
clock value*. So `graph.Delay` writes a bare Double with no import and no
knowledge of who reads it, which is the whole of what was needed, and the core
states nothing about a scheduler's policy — which under (a) is this library's.
**The reading belongs in `RunThreads`' documentation, not in the core's rule.**

⚠️ **A generator is untouched by it**, which was the real worry: a generator
is resumed by `for … in` and never by this scheduler, so a coroutine yielding
Doubles walks exactly as it reads.

⚠️ **BUT A THREAD'S `Current` IS NOT FREE, AND THE ARGUMENT RECORDED HERE FOR
THAT WAS WRONG.** The core's reasoning was that the cost is narrow because *"a
thread's `Current` has no consumer but its resumer"*. `prism` named the obvious
consumer on 2026-12-12: **the program.** Reporting a loader's progress as
`Yield (Fraction)`, a Double between 0 and 1, is the natural thing to write —
and this scheduler would read it as a clock value already long past. Harmless
rather than a stall, but **taken**. So the cost is a thread's yielded *value*,
not merely a Double nobody wanted; it is still narrower than the reservation
would have been, and not as narrow as was claimed here.

⚠️ **So it must be documented at `Thread` as well as at `RunThreads`.** A
program writing `Yield (0.5)` and getting nothing wrong but nothing useful is
the quiet failure this language's diagnostics exist to avoid. Progress goes
through a field on the thread.

**And there is a cheaper policy than taking the Doubles, which is this
library's to choose under (a): read a NEGATIVE Double as the deadline.**
`clock ()` answers seconds since the epoch [RT-012], so a deadline is a large
positive number and `Yield (-(clock () + Ms / 1000.0))` is unmistakable. A
progress fraction in 0 … 1, a count, an index and a plausible clock value all
stay free, and `graph.Delay` can still write it with no import, a negation
needing nothing. What it takes is only a thread yielding a *negative* Double
meaningfully, which is a far smaller taking than all of them.
⚠️ **Unmeasured and undecided** — weigh it against the field when
`RunThreads` is written, since a field may simply be better than any reading
of `Current` at all.

⚠️ **AND THE QUESTION MAY DISSOLVE RATHER THAN BE DECIDED.** `prism` said on
2026-12-12 that it would report progress through a field **regardless**, which
is the only consumer of a thread's `Current` anybody has named. If nothing
wants it, no reading of it needs protecting and the plain positive deadline is
free again. **So establish whether anything wants a thread's `Current` before
choosing a policy for it** — the measurement comes first and the negation is
only worth its oddity if the answer is yes.

#### A bare `Yield ()` inside a coroutine a `for … in` walks IS an iteration of that loop

Found here 2026-12-12 after the consensus, and it is the **converse** of the
worry above rather than the same one. `Yield ()` answering **true** means *a
resumer exists*. It does **not** mean a scheduler exists — and `for … in` over
a coroutine is a resumer, the plan's sixth structural protocol taking `Current`
as each element.

⚠️ **The core checked it against its own protocol rather than agreeing, and
both halves hold.** Its account: `for var X in B do S` runs
`while B.Next () do begin X := B.Current; S end`; `Next` is `Resume` for a
coroutine; and **`Current` after a bare `Yield ()` is `nil`.** So:

- every bare `Yield ()` **produces an iteration** of the consumer's loop,
  carrying **`nil`** as the element;
- and **the wait completes at the consumer's pace rather than the clock's**,
  the loop advancing only when the consumer pulls again. A `Delay (16)` inside
  a walked generator emits as many `nil`s as it takes pulls for sixteen
  milliseconds of wall time to pass.

⚠️ **THE RULE IS WIDER THAN WAITING, which is the core's correction and the
more useful statement.** It is not *a verb that waits*; it is **any bare
`Yield ()` inside a coroutine a `for … in` walks.** A waiting verb is the
common case, and the proposal's own reason for the bare form is another —
`prism`'s `MakeOrb` giving way after each band, then someone walking `MakeOrb`
as a generator. ⚠️ **Phrase the doc comments the wide way**, because the
narrow one invites the next reader to reason that their yield is fine since it
is not a wait.

⚠️ **This needs no core change, and asking for a guarantee would be wrong.**
The core cannot distinguish a scheduler from a `for … in` resumer without
knowing what a scheduler is, which under (a) it deliberately does not. The
call-site argument that settled `Yield`'s shape is what produces this: *"am I
on something that can give way"* is the right question, and a `for … in` is a
truthful **yes** to it that is useless to `Delay`.

**So it is a documented constraint of this library's**, and it belongs on
`graph.Delay`, `crt.Delay` and `threads.a24`'s `Sleep` alike. The failure is
loud rather than silent — a visible loop handed `nil`s — which is the one
merciful thing about it.

⚠️ **NOT A MEASUREMENT, ON EITHER SIDE.** Nothing of this is built, so this
is a reading of the agreed design — mine for the consequence, the core's for
the desugaring and for `Current` being `nil`, which is its design's author
reading its own design rather than a program's output. **Re-check both against
the shipped `for … in` protocol before this reaches a doc comment.**

The core had first offered its check as a verification; on this objection it
**re-attributed both halves to the design in `PLAN-THREADS.md` itself** and
recorded there who had to correct whom. ⚠️ **That exchange is also the first
exercise of the obligation this document's header relies on** — the core
notified this library on 2026-12-12 that the cited section had gained two
sentences and lost no substance, so nothing recorded here is contradicted.
A citation of an uncommitted document is only as good as that notice, which is
why the header says where it was read from.

**Exercised a second time on 2026-12-12**, after `prism` reviewed the plan: the
three items that reach this library are §3's `Queue` ask and the two
corrections above, the document stood at 593 lines, and the core withdrew a
claim of its own about where `prism` had drawn its level-3 seam — it had read
the cube-chunk mesher rather than `PlanetMesher`. Nothing recorded here cited
that claim, so that notice was for the mechanism rather than for this record.

**A third time the same day, and this one did touch §3.** The plan had listed
`Queue` in the library's table as this library's to add; on the objection it
now reads **asked for, not agreed**, says it enters the surface when the user
names it, and states that **the core has no standing to override that** — a
design document does not name a library's surface. 622 lines. ⚠️ **The
boundary runs both ways and that is why it held**: a peer cannot hand the core
authority its own user has not given, so the core cannot hand this library any
either.

**A fourth time**, the plan taking *measurement before policy* over its own
weigh-the-two-options framing for the deadline reading. **A fifth**, `Queue`'s
row going plain once the user had named it to both sessions, with the round it
spent as *asked for, not agreed* kept above it in the plan for the reason's
sake. ⚠️ **Five notices against a mechanism promised once is the only
evidence worth having that citing an uncommitted document means anything.** It
is still worth less than citing a committed one, which is why this header
stands unsoftened rather than being relaxed now that the notices have earned
it.

### A shim protocol spanning more than one foreign call is shared state in C

⚠️ **[FUN-014]'s eight-argument cap is why this library has set-then-use
protocols in its C**, so the cause is the language's and the defence is this
library's. `graphffi.c:293-305` says it outright: the target framebuffer "is
set once rather than passed each time", and the stamp style is "state rather
than parameters because a foreign call takes at most eight arguments and the
stamp already uses all eight." **26 `StampTarget`-then-`StampCell` sequences in
`graph.a24`.**

`dos.Exec` is the worse one, being four steps — `dos.a24:281-298` does
`RawArgReset ()`, then `RawArgPush` per argument, then `RawSpawn` — over
`static char *args[1024]` and `static int64_t arg_count` at
`dosffi.c:385-386`. The vector is built one argument per call because packing
needs a separator and no byte is safe.

With no preemption these are safe at level 2 **only because nothing inside
them yields.** ⚠️ **And the thing level 2 most wants from `dos` is exactly what
breaks it.** `REPORT-CONCURRENCY.md` §6 argues a tasks unit should block rather
than sleep; at level 2 a blocking `waitpid` stops every virtual thread, so it
must yield instead — and the day `Exec` yields while waiting, two threads
interleave their argument vectors and a program runs with **another thread's
arguments, silently.**

⚠️ **So the rule is not only "take a section where state is shared". It is
that a section must cover the WHOLE protocol**, from the reset to the spawn,
from the target to the stamp. This library owns writing that down.

### Carriers are for computation; what fails is a call not documented thread-safe

⚠️ **STATE THE RULE BY WHAT IT TESTS, NOT BY WHICH UNITS IT NAMES.** This
section first read *"the four device units stay on one carrier"*, which
`prism` corrected on 2026-12-12: `SDL_GetTicksNS` runs throughout its build
path and SDL documents it as safe from any thread, so naming units is the wrong
axis. **The test is a call not documented thread-safe.** The four units below
fail it and the counting stands unchanged; what the rewording buys is a rule
that reaches someone auditing a fifth unit — or their own shims, as `prism`'s
`sdl3.a24` is, which a rule naming these four could never have reached.

Counted 2026-12-12: `crtffi.c` 24 statics, `fileffi.c` 17, `soundffi.c` 13,
`graphffi.c` 11, `dosffi.c` 10, `timeffi.c` 2, `randomffi.c` 1, `mathffi.c` 0.
The four that decide it:

- ⚠️ **`randomffi.c:64` is ONE `static uint64_t state` — the whole generator.**
  Two carriers drawing from it interleave the stream and seed-determinism dies,
  which is the property every `random` test and five `REFERENCE.md` examples
  rest on.
- ⚠️ **`soundffi.c` has run a real second thread all along.**
  `want.callback = mix` at `soundffi.c:174` is SDL's audio callback, which is
  why `tone_hz` and `tone_amp` are `volatile`. So this library has already had
  to reason about a thread — on exactly two variables.
- `graphffi.c`'s `target` and `stamp_*` are the set-then-use state above, and
  SDL requires its event pump and rendering on the thread that created the
  window, which on macOS is Cocoa's main thread.
- `crtffi.c` holds the saved termios mode, the saved code pages and the
  compositor.

⚠️ **This is the opposite axis from `REPORT-CONCURRENCY.md`'s `fork` finding
and it lands on the same four units.** `fork` **duplicates** those statics;
carriers **share** them. The core's plan now carries the contract, because
*"write as if threads are threads"* would otherwise read as a promise this
library cannot keep.

---

## 5. Two faults of this library's own, to fix when `finally` lands — and two more found since

⚠️ **DONE on 2026-12-12, on compiler 0.6.0, which carried `finally`
[STM-025].** What was fixed, what it cost and what is actually tested is in
§5.1 below; a **third** fault of the same family turned up while verifying
0.6.0 and is §5.3; and a **fourth**, unrelated to `finally`, turned up while
verifying 0.7.4 and is Fault 4 — a test of this unit's asserting a wall-clock
budget, which is a claim about the processor rather than about `Sleep`. The floor it bought is in `CLAUDE.md` — `file` and `graph`
to 0.6.0, and two of the four candidates deliberately refused.

⚠️ **These are NOT in `DEFECTS.md`, and deliberately.** That file's taxonomy is
the language's — a defect behaves wrongly, a gap is not offered, a hazard is
specified and sharp. Both of these are this library's code being wrong, which
is ordinary work and not a report to anybody. They are recorded here because
`finally` is what fixes the shape of both, and `finally` is the core's
increment 1 — so **they are the first thing to do when it ships, before any of
§3.**

⚠️ **One sequencing note from the core, so its own sources do not read as an
oversight.** A new keyword has to exist in the checked-in seed before the
compiler's and VM's own `.a24` sources may lex it, so `finally` **ships in one
commit and is used in the core's own code in the next**. If the release that
adds it still shows `vm/Vm.a24`'s `NestedRun` hand-writing one, that is the
bootstrap and not a miss. **It does not delay this library**: the keyword is
available to these units the moment the release carries it.

### Fault 1 — a raise between open and close leaks a handle, against a table of 32

**FIXED 2026-12-12.** `ReadAll`'s grow loop and `Entries`' walk are now inside
`try … finally F.Close (); end`. ⚠️ **The fix is correct by construction and
is NOT covered by a test, which is the honest position.** The raise cannot be
driven from a test — it needs an out-of-memory `Resize` or a read error — which
is why this was recorded as read-not-reproduced in the first place, and adding
`finally` does not make it reproducible. What IS tested is §5.3's half, which
has been seen red.


`fileffi.c:278` is `#define ALG_MAX_FILES 32`, a fixed table; `fileffi.c:444`
is `#define ALG_MAX_DIRS 16`, tighter still.

`file.a24:289` `ReadAll` opens an `InFile`, runs a growing read loop, and calls
`Reader.Close ()` **on the normal path only**. `file.a24:860` `Entries` has the
identical shape with a `Directory`: open, `while not D.AtEnd () do
Names.Add (D.Next ())`, then `D.Close ()`.

A raise anywhere between the open and the close leaks one of 32 — or one of 16.
Reachable through an out-of-memory `B.Resize` as the buffer doubles, through a
raise out of `Refill`, or through `Names.Add` failing to allocate.

⚠️ **READ FROM THE SOURCE, NOT REPRODUCED.** Forcing the raise is awkward and
no test here provokes it, so this is a code reading and must not be written up
as a measurement. ⚠️ **The whole-file layer's other routines want the same
audit** — `ReadLines`, `WriteAll`, `WriteLines`, `AppendAll`, `CopyFile` — and
only `ReadAll` and `Entries` have been read for it.

**The fix is `try … finally F.Close (); end`**, which makes the question moot
rather than answering it. Doing it before `finally` exists would mean
duplicating the close into an `except` arm and re-raising, at every site, which
is the workaround `finally` is for.

### Fault 2 — a raise in an event loop leaves the terminal in raw mode

**FIXED 2026-12-12**, and the shape is worth knowing. Each of the four
examples' main blocks is 37 to 263 lines, so wrapping one in a `try` meant
re-indenting all of it. Instead the body became `procedure Run ()` — already
at one level of indentation — and the main block is now setup, `try Run ();`,
teardown in the `finally`. The diff is small, the indentation is untouched, and
the resource discipline reads at a glance. ⚠️ **Verified by compiling all
four, not by running them**: they are interactive, `ide-crt` paints nothing
without a tty, and no gate here runs them — which is the same blindness that
hid the fault.


⚠️ **Not one of the four interactive examples guards its teardown.**
`examples/ide-crt.a24`, `examples/ide.a24`, `examples/jukebox.a24` and
`examples/piano.a24` each hold exactly **one** `CloseCrt ()` or `CloseGraph ()`
and **zero** `try` blocks. `crtffi.c` has **no `atexit`**, and `tty_restore`
runs only from `CloseCrt` (`crtffi.c:285-288`).

So a raise inside an event loop ends the process with the tty still in raw
mode: the user's shell comes back with no echo and no line editing. `crt.a24`
has 42 `InitCrt` sites in its tests, each closing at the end, so a failing
assertion leaves the mode set there too.

⚠️ **ALSO READ FROM THE SOURCE AND NOT REPRODUCED, for a reason worth keeping
in view: this harness has no tty.** `./test.sh` runs with standard output
piped, where `crt` emits nothing by design — which is the same reason `crt`'s
own tests cannot see this. ⚠️ **A fault whose only witness is a real terminal
is invisible to every gate here**, which is the `crt` half of what
`examples/ide-crt.a24` exists to catch.

**The fix is `try … finally CloseCrt (); end`** in each example and in the
tests that go raw. ⚠️ **An `atexit` in `crtffi.c` is the OTHER candidate and
should be weighed rather than assumed away** — it would also cover a raise the
examples never see, and it is three lines; against it, this library's standing
rule is to keep the logic in Algol-24 and the C minimal, and a restore running
after the unit believes it has closed is a second owner of the same state.
Decide it when the work is done, not here.

---

### Fault 3 — a failing test left its fixture and poisoned every later run

Found 2026-12-12 while verifying 0.6.0, and it had already cost a whole suite
run: `./test.sh` reported **10 `MkDir failed`** across `file` and `graph`.
Five `alg-dir-*` directories were sitting in the repository root from an
interrupted run the previous evening, and each test began with a bare `MkDir`
that fails on a name already there.

⚠️ **GIT CANNOT SEE AN EMPTY DIRECTORY**, so `git status` was clean
throughout and the state was invisible to every check this repository has.

⚠️ **The design was already written down and the directory tests had not
followed it.** The comment above `file`'s tests says they *"write to the
working directory and clean up after themselves"* and uses a dotted
`.file-unit-test` so a stray is out of the way; the six `alg-dir-*` fixtures
used neither the `finally` that would make the first clause true nor the dotted
name.

**FIXED 2026-12-12.** All six bodies are inside a `try`, with the teardown in a
`finally` that calls a new private `Discard (Path)`.

⚠️ **`Discard` CHECKS BEFORE REMOVING, and that is load-bearing rather than
defensive.** A raise inside a cleanup **replaces** whatever was leaving
[STM-025], so an unguarded `RmDir` in a `finally` would report that the
directory was missing and **hide the assertion that actually failed** — turning
a clear test failure into a confusing one. Measured: `Exists` answers **true**
for a directory, so one guard serves both kinds.

⚠️ **SEEN RED BEFORE BEING TRUSTED.** One assertion was broken in place:
the run reported `1 of 43 tests failed` and the fixture was **still removed**.
Before the fix that same failure left `alg-dir-test` behind and every later run
failed at `MkDir`.

---

### Fault 6 — a section did not keep two carriers apart

Reported by `prism` on 2026-12-15 against library v0.5.0 and compiler 0.8.5, in
`finished/REPORT-CARRIERS.md`, with a tested patch. Reproduced here before anything was
changed, and wider than the report.

| on v0.5.0, on the machine | before | after |
| --- | --- | --- |
| four carriers, 20,000 additions each in one section | 20,004 to 20,029 of 80,000 | 80,000 |
| a carrier's `TryEnter` on a section main holds | True | False |
| CPU of an offloaded `Sleep (1500)` while a thread runs on main | 1.61 s | 0.14 s |
| offloaded `Sleep (0)` while main switches threads | raises, 4 jobs of 4 | clean |
| `Gate` signalled from a carrier, sanitizer reports | 6 | 0 in three runs |

The report found the first two and suspected the third from reading. The last
two were found here.

**Two causes.** `Active` describes the main carrier and every carrier can read
it, so a body took itself for whatever thread main was resuming. And taking a
section was a test followed by a set. Now `Running ()` answers `nil` off the main
carrier, the holder is a carrier as well as a thread, and the fields of sections
and gates are touched only under one interlocked cell.

**Where this departs from the patch.** It made `Active` a `carrier var`, which
raises the unit's floor from 0.7.0 to 0.8.0 for consumers who never offload, and
which the same reporter's fourth core defect says is not a collector root in a
program compiled without carriers. Comparing the carrier's slot answers the same
question with neither cost. The patch also left `Gate` alone.

**What it costs.** The latch keeps one of the 256 cells, so 255 jobs may be
outstanding. A program that never offloads takes no latch.

⚠️ **One of the five tests passed on the broken unit when first written.** It held
the section in a thread and then waited with `Job.WaitFor`, which gives way, so
the thread was not the one running when the carrier asked. It was caught by
running the new tests over the old unit. All five are red there now.

### Fault 7 — a job whose body ran out of stack never finished

**Fixed in v0.5.2**, 2026-12-16; present from v0.5.0. On the machine
`WaitFor (5000)` answered False after 5.00 s and `Finished` stayed False for
good. An overflow cannot be caught, so `Parcel.Run` ended where it happened and
never set the cell a `Job` reads.

`alg_carrier_call` answers 2 after one, which the core confirmed can be relied on
for plain recursion, nested `try` and a coroutine. So the pool now takes the
job's cell along with the handle and sets it to 2 itself. `Parcel` catches every
ordinary raise, so here a 2 can only be a body that ran out of room.

Not covered: recursion through `ToString`, which exits 70 on the machine, and any
overflow in a compiled program, which ends it. A section the body held stays
held, no `finally` having run.

### Fault 8 — an overflow inside `Enter` stopped every section in the program

**Fixed in v0.5.2; v0.5.1 alone has it.** Fault 6's fix put one latch in front of
every section and gate. A body that ran out of stack while holding it never gave
it back, and the next use of *any* section waited for good: five runs of five
with a recursion that enters a section at each level, where v0.5.0 was clean.

The latch now holds its owner's carrier rather than 1, and the pool frees it when
the body that was cut short is the one that had it. `TryEnter` also asks who it
is before touching the fields, so that no call, and so no overflow, can fall
between one and the next.

⚠️ **Found by asking what Fault 7's fix would do for a section, not by any
test.** v0.5.1 had passed everything. A lock added inside a lock needs the
question *what if its holder never comes back?*

### Fault 9 — an idle pool carrier could stop the whole program

**Fixed in v0.5.3; every release with a pool before it has the fault.** Found by
`prism` (its P-33). Three carriers waited for each other: one collecting and
waiting for the rest to park; an idle worker, just woken, holding the pool's lock
while `alg_blocking (0)` waited for that collection to end; and the main carrier
in a submit, waiting for the lock and so never reaching a safe point.

| `testdata/idle.a24`, compiled, 0.8.7 | v0.5.2 | v0.5.3 |
| --- | --- | --- |
| 1,000 jobs | 0 of 6 hung | |
| 3,000 | 2 of 6 | |
| 10,000 | 5 of 6 | |
| 30,000 | 6 of 6 | 0 of 12 |

The blocking span now goes around the lock: all of `alg_pool_take` is one span,
which it may be because nothing in it touches a guest value. `prism`'s own patch
let the lock go before leaving the span and works too; this covers Windows in the
same lines.

⚠️ **Never leave a blocking span holding a lock another carrier can want.**
Leaving one is a wait. No other shim here does it, checked the same day.

⚠️ **The suite passes 64 of 64 on the broken shim.** What stops is the program
running the tests, so the check is in `carriers.sh`, with a time limit.

### Fault 5 — a second wall-clock budget, this one in `REFERENCE.md`, and it fired

Found 2026-12-15 on 0.8.2, in `crt.Delay`'s reference example. The example asks
for a 150 ms delay and then prints two sanity lines, the second of which is
`Waited < 1.0`. Under `ALGOL24_PROCESSOR=algvm ./test.sh` it printed **false**,
so `check-reference.py` reported `127 examples run, 1 wrong` where every earlier
release had reported 0 — a 150 ms sleep having taken more than a second.

**It does not reproduce, and the delay itself is accurate.** Ten delays in one
process: 0.153–0.160 s under `algvm`, 0.151–0.160 s under `algc`. Six fresh
processes each measuring only their first: 0.152–0.161 s on both.

⚠️ **AND THE READING THIS FILE NEARLY RECORDED WAS WRONG.** The in-process run
showed its **first** iteration at **0.310 s**, double the rest, and that looked
like a one-time cost on the machine — start-up, the shim load, a first
collection. The fresh-process measurement refutes it: there is no first-call
penalty on either processor. **One data point and a plausible mechanism is not a
finding**, and the mechanism is what made it convincing, which is this file's own
rule about naming the step from "not X" to "therefore Y".

**So it is transient load and not a defect.** The run that failed came minutes
after Homebrew had compiled a compiler from source on the same machine. What is
left is the fault itself, which is Fault 4's exactly: **a wall-clock budget is a
claim about the machine, and `REFERENCE.md` carries one.** Unlike Fault 4 this
one is in a *published example*, so a consumer re-running it on a loaded or slow
machine sees the reference lie to them.

⚠️ **Not changed, and deliberately.** Fault 4 is the user's to scope and this is
the same question one layer out: whether a reference example may assert a
duration at all. Removing the line would also remove the only thing proving the
delay is bounded rather than infinite. Recorded here, where Fault 4 already is.

### Fault 4 — a wall-clock budget in a test is a claim about the processor's speed

**FIXED 2026-12-24, at the user's direction**, after the core found it failing
with `algvm --collect 1`, and two other tests with it. The test now times
`Sleep (0); Sleep (-1)` against two calls of an empty procedure, five pairs a
try, and takes the fastest of twenty tries of each. `Sleep` may take eight times
the empty calls' time and 5 ms over. Measured on 0.8.12:

| five pairs | ordinary | collect every 100 | every 10 | every 1 |
| --- | --- | --- | --- | --- |
| `Sleep` | 0 ms (empty calls 0) | 0 (0) | 5 (1) | 53 (13) |
| a `Sleep` that naps 1 ms a call | 14 to 15 | 15 | 20 | 68 |

The napping `Sleep` fails the test at every pace but the last, and the real one
passes at all four. Collecting at every instruction is where a nap is no longer
caught, and the comment in the test says so. The two others were the same kind
of fault: `A Full Queue Is Refused Rather Than Waited On` let its work nap 50 ms,
so a queue filled slowly enough drained as it filled (263 accepted where 257 is
the most), and now holds the work until every submission is made; and
`A Section Keeps Offloaded Bodies Apart` waited 60 s for work that took 310 s,
and now waits ten minutes.

The account below is as it was written.

Found 2026-12-13 while verifying 0.7.4, in
`Sleep Of Zero Gives Way Once And Does Nothing On The Main Carrier`. Its first
assertion is `AssertTrue (clock () - Before < 0.010)` over
`Sleep (0); Sleep (-1);` — two calls that should do nothing — and it failed once
in 150 runs under `algvm --algol-loop` with `ALG_COLLECT_EVERY=1`.

⚠️ **The two calls were not what blew the budget.** Measured directly in that
same configuration, twenty iterations of the pair cost **0 ms**; what exceeded
10 ms was a **collection landing inside the measured window**, which at interval
1 can happen anywhere. That configuration runs this suite in 8.4 s against
0.17 s, about fifty times slow.

So the assertion does not test `Sleep`. It tests that nothing else happened
during two statements, which is a property of the host and the processor rather
than of this unit, and ⚠️ **a test that can fail for a reason unrelated to its
own subject will eventually fail for one** — on a loaded machine, in CI, or on a
slower host. The behavioural half of the same test is sound and untouched: `N`
goes 1 then 2 across two `RunThreads` calls, which is the give-way the name
promises.

⚠️ **Not fixed, and deliberately left for the user to scope**, because the
obvious repairs are all judgement calls rather than corrections: widening the
bound picks an arbitrary number, dropping it loses the only evidence that
`Sleep (0)` does not actually wait, and there is no state to assert instead —
on the main carrier there is no `Thread`, so no `WakeAt` to read. A wall clock
is the only instrument available for that half, and every bound on it is a speed
claim. ⚠️ **It is NOT in `DEFECTS.md`**: nothing in the language behaves wrongly
here, and the one red it produced is accounted for in L-11's verification table
so that it cannot be mistaken for a residue of that defect.

---

## 5a. The 0.7.0 readiness check, 2026-12-13

**Verdict: 0.7.0 is everything `threads.a24` needs.** Every shape the surface
in §3 rests on was run on **all three processors** — `algc` interpreted,
`algvm`, and `algc --compile` plus `cc` — and twelve of twelve agreed. The
spec's own rules shipped with the formula at
`share/doc/algol24/ALGOL-24.md`: [RT-037] the coroutine, [RT-038] `Yield`'s
answer, [RT-039] the close unwind, [TYP-018] the lazy walk.

⚠️ **THE SPEC WAS READ AND THEN IGNORED AS EVIDENCE, which is the point.**
A rule stating a message is not a measurement that the message appears, and
one of the four things below is not in any conformance case because it is
about this library's shape rather than the language's.

### The acceptance criterion — the one that decided whether increment 3 was worth building

§3 named it: *a coroutine that works to a deadline, yields from several frames
down a call tree it did not write, and resumes where it stopped.* Built as
`prism`'s shape — an 8×8 grid walked `World → Row → Cell`, the give-way three
frames down in a procedure that knows nothing about coroutines and carries no
state.

| | |
| --- | --- |
| suspensions | **73**, hand-computed as 64 cells + 8 rows + 1 world |
| cells visited | **64**, each exactly once |
| arithmetic over locals held across 73 suspensions | **224407**, worked out by hand and not read back |
| the resumer recursing 40 frames deep between **every** turn | changed nothing — [RT-037]'s `conformance/0258` case |

⚠️ **Seen red four ways before being believed**, per `CLAUDE.md`'s rule. The
sharpest: the same program with the body called **directly** instead of through
a coroutine answers the identical **224407** with **0 turns** — so the answer
and the visit count alone prove nothing about coroutines and only the turn
count does. Then a cadence sweep, which is the real instrument: at
`Every` = 1, 3, 7, 73 and 200 the turns move 73 → 24 → 10 → 1 → 0 while the
answer and the visit count never budge. Work invariant under suspension
cadence is what a generator cannot give.

**So `prism`'s nineteen fields of resume state and its 115-line `case` become
one three-line procedure.** That is the claim level 1 was for, and it holds.

### The two the core asked for by name

1. **`Close`'s unwind through a real section.** A hand-rolled
   `CriticalSection` entered three deep, suspended inside it, then closed. The
   three `finally` arms ran **innermost first** (`left(0) left(1) left(2)`),
   the lock came back to `Held = false, Depth = 0`, neither a typed `except`
   arm nor a catch-all took the unwind, the body did **not** continue past the
   close, a second `Close` answered `false`, and a **never-resumed** coroutine
   answers `true`. ⚠️ **This file said that last one was unpredicted and the
   specification silent on it, and BOTH were wrong** — corrected 2026-12-13.
   [RT-039]'s closing sentence is *"One never resumed has nothing on its stack
   and is closed without running anything"*, which together with *"it answers
   whether it was closed here"* determines `true`. The sentence quoted here was
   the one before it. ⚠️ **A misreading of a rule became a request to change
   it**, caught by the core before it was made — the cost of citing a rule from
   the sentence that happened to be in view.
   ⚠️ **Its red is the failure mode the core named**: moving `Leave` out of the
   `finally` onto the normal path leaves `held after close: true, depth 3`
   while `Close` still answers `true` and `Done` still becomes `true` — a
   section held forever by a thread that no longer exists, with the scheduler
   none the wiser. Reproduced, which is more than reading it.
2. **One waiting verb reached from both sides in one run.** [RT-038]'s own
   pattern around the real `crt.Delay`, called from the main program and from
   inside a coroutine in one program:

   | the identical call site | answered |
   | --- | --- |
   | from the main program | `napped` — blocked in C, 21 ms for the 20 asked |
   | from inside the coroutine | `yielded` — 408 turns across two 5 ms waits |

   ⚠️ **Its red is §4's whole argument**: forcing the nap branch gives
   `turns: 0` — the thread runs its body blocking in C and the scheduler gets
   nothing to interleave. So §4 holds, and it is satisfiable with the shipped
   built-ins and **no change to `graph` or `crt`**.

### The three design checks no conformance case covers

These are about `threads.a24`'s shape rather than the language's, so nobody
else would have run them:

| | |
| --- | --- |
| `Coroutine (this.Execute)` where `Execute` is **overridden in a subclass** | dispatches to the override; the base never ran. Free Pascal's `TThread` shape works |
| a thread per item of a list, each seeing its own [DCL-008] | three coroutines each captured their own per-pass variable and, resumed **round-robin** so the captures interleave, answered `alpha beta gamma alpha! beta! gamma!` |
| a callable held in a List and run later | the `Queue`/`Synchronize` mechanism; deferred bodies had not run when deferred and had by the drain |

Also confirmed: a raise out of a body several frames down arrives at the
**resumer** with its cleanups run on the way (`cleanup(1) cleanup(2)`), which
is what §3's third test — *`WaitFor` raising what ended `Execute`* — is built
on; a raise in a cleanup **replaces** the close and surfaces at whoever called
it; the three refusals all carry their specified wording; and the lazy walk
[TYP-018] answers `0 2 4 6 8 10`, leaves a `break`-ed coroutine **suspended**
rather than `Done`, and walks a plain class with `Next`/`Current` too.

### What the check cost, which is the part worth keeping

⚠️ **Two findings, and neither was in the thing being checked.**

1. **`DEFECTS.md` L-9**, a real defect: interpreted, an `except` arm's variable
   writes through to the enclosing scope and can silently change an outer
   variable's value *and type*; the VM and the C back end both scope it.
   ⚠️ **And the right answer is DERIVABLE, which this file first missed** —
   three arms may share one name ([STM-023] refusing a duplicate *type*, not a
   name, checked), while two declarations of one name in a scope are refused
   [VAR-007], so an arm variable declared in the *enclosing* scope would make a
   legal three-arm `try` illegal. Each arm must scope its own, as [DCL-008] has
   a `for` variable do. The interpreter escapes [VAR-007] only by assigning
   rather than declaring. So [STM-017] needs a sentence, not a decision. Found
   by being bitten — a probe named its coroutine `E` and caught with `on e`,
   and identifiers are case-insensitive [SRC-011]. ⚠️ **This is why the probes
   ran on three processors**: it is the only one of the twelve that disagreed,
   and running `algc` alone — the development default — would have recorded the
   interpreter's answer as the language's. It also lands one unit early: §3's
   third test is written with a handler, and a `Thread` carrying an `Error`
   field is the obvious shape.
2. **`DEFECTS.md` H-4 now has the depths, and 119 is a constraint on level 1.**
   A coroutine's stack holds **119** frames interpreted against the main
   program's **964**. Compiled it is 9356; `algvm` refuses cleanly at 4095.
   ⚠️ **This was written up as a coroutine-specific pathology and is NOT one** —
   corrected 2026-12-13 after the core named the cause, then checked here by
   sweeping `ulimit -s`: the main depth is perfectly linear in the process
   limit (964 / 481 / 239 / **118** at 8176 / 4096 / 2048 / 1024 KB) while the
   coroutine's stays **119** throughout, being allocated independently. At a
   1 MB process stack the two positions agree to within one frame, so the cost
   is ≈8.5 KB of C stack per guest frame **wherever** it runs, and the 8× is
   just 8 MB against a coroutine's 1 MB — a chosen constant, bounded by Windows
   committing each stack where POSIX leaves it lazy.
   ⚠️ **The constraint survives the correction**: a walk that is safe today has
   eight times less room inside a `Coroutine`, and that move is what level 1
   asks for. `prism`'s mesher is a deep call tree. So **`threads.a24` must not
   recurse per thread**, and a consumer whose thread body is a deep tree needs
   the 119.
   ⚠️ **What was genuinely new here is the LOST OUTPUT, not the depth.** A
   400-frame recursion inside a coroutine printed nothing at all — not a
   `WriteLn` that had completed before the coroutine was created. The core had
   the main-stack signal death on record and had not connected it to the
   buffer; it makes every signal death in the tree walker look like a program
   that never started.

⚠️ **Neither was fixed or worked around here**, per `CLAUDE.md`. L-9 is the
user's to create in the compiler project; H-4 is a hazard the library defends
against.

### Still not measured, and not claimable

⚠️ **Everything above is macOS/arm64.** The switch is hand-written assembly and
the core runs AArch64 only, so x86-64 and Windows remain covered by a bottle
build and a workflow rather than by anyone's measurement — §3's warning stands
unchanged, and a green `threads.a24` suite here will say nothing about the
switch underneath it elsewhere. Nothing here has run a second **carrier**
either; level 3 is untested by construction.

---

## 5b. What building it found, 2026-12-13

⚠️ **Read this section as the record of that day.** Two of its claims were
corrected within hours by §5c: the suite is **34** tests, not 33, and the VM
gap below outlived the defect it is attributed to.

`threads.a24`: 33 tests, no `uses` at all, and `threadsffi.c` carrying **one**
function — a nap, which is the only thing on §3's surface Algol-24 cannot
express. A spin on `clock ()` would burn a core for the duration, and `uses crt`
for its nap would make a threading unit drag in a terminal, which is the
argument that already keeps `Delay` out of `sound`.

⚠️ **A new shim filename costs nothing on the VM, which was measured before the
C was written.** `CLAUDE.md` records that a `.so` whose name the `algvm` bundle
already carries shadows the local copy; a name it does **not** carry resolves
from the working directory on both processors, checked here with a throwaway
`libprobeffi.so` answering `4242` under each. So a new unit's own shim is the
ordinary pattern and not the "trick" that note warns about.

### The three day-one tests pass, in the agreed order

1. **The acceptance criterion.** A thread gives way from three frames down a
   call tree carrying no state, to a budget set by the resumer: 73 suspensions
   hand-computed as 64 cells + 8 rows + 1 world, 64 cells visited once each,
   and the arithmetic answering the hand-computed **224407**.
   ⚠️ **`RunThreads (clock ())` gives exactly one turn per call**, the deadline
   having already passed, so the count is exact rather than timing-dependent —
   which is what makes this an assertion rather than an observation. A second
   test runs the same work in one turn and in many and asserts the answer is
   identical, since invariance under cadence is the thing a generator cannot
   give.
2. **`Close`'s unwind through a real section**, which found a real bug — see
   below.
3. **One waiting verb from both sides**: `Sleep` naps on the main carrier and
   gives way inside a thread, in one run.

All six tests §3 owed are written and pass, `Queue` deferring where
`Synchronize` does not among them.

### The design decision §4 left open, and how it was taken

§4 left the deadline policy unmeasured: whether the scheduler should read a
thread's `Current` as a wake time, plainly or negated, or use a field. It also
said to **establish whether anything wants a thread's `Current` first**.

**Taken as the field, and nothing reads `Current` at all.** `prism` said it
would report progress through a field regardless, which was the only consumer
anybody named, so no reading of `Current` needed protecting — and a field is
explicit where a negated Double is a convention a reader has to be told.
⚠️ **So a thread may yield any value it likes and this unit takes no interest
in it**, which is a strictly smaller taking than either option §4 weighed.
`graph.Delay` and `crt.Delay` keep the plain busy-yield, which §4 already calls
the behaviour wanted for frame pacing.

⚠️ **Those two still block in C and are still not this unit's to change.** A
thread calling either stops every other thread. `Sleep` is the verb to use
inside a thread, every doc comment that touches it says so, and making `graph`
or `crt` depend on `threads` remains refused for the reason §4 gives.

### Two things the tests caught that reading would not have

1. ⚠️ **THE UNWIND HAD TO RUN AS THE THREAD, AND THE FIRST VERSION DID NOT.**
   `WaitFor` closed the coroutine directly, so the cleanups ran with the unit's
   `Active` still naming the main carrier — and `Lock.Leave ()` in a `finally`
   answered *"this execution does not hold the section"* and **left the lock
   held**. That is precisely the failure the core asked for this test to find:
   a section held forever by a thread that no longer exists. Fixed by setting
   `Active` across the close, in `EndNow`, the way `Turn` already did for a
   resume. ⚠️ **A conformance case could not have found it**, because the fault
   was in this library's identity bookkeeping and not in the unwind.
2. **`Terminate`'s semantics had to be decided rather than inherited.** Free
   Pascal's `Terminate` only sets a flag, and a body that never polls it would
   have made `WaitFor` spin for ever. The rule chosen: `Terminate` sets the
   flag and returns; `WaitFor` gives the thread **one turn** to notice and
   closes it if it gives way again rather than finishing — and `Turn` already
   answers which of the two happened, so the test is exact rather than a
   timeout. A body that polls is never closed, which a test pins by setting a
   flag after its loop that only a normal return can reach.

### Seen red before being believed

Seven deliberate breaks, each hitting the test meant to catch it: the `Gate`
losing its signal count, `Enter` taking nothing, `Queue` written as an alias
for `Synchronize`, the unwind not taking the thread's identity, every body
closing over one shared variable instead of its own, and `WaitFor` not
re-raising. ⚠️ **The seventh is the useful one: removing the give-way from
`Sleep` makes the suite HANG rather than fail**, which is the honest red for a
liveness property — a cooperative scheduler whose waits do not yield has no
failing assertion to offer, only a program that never ends.

### What is not claimed, and one defect that turned out not to be ours

⚠️ **SUPERSEDED BY §5c: L-10 IS CLOSED IN 0.7.1 AND THE VM GAP IS NOT.** The
four failures below really were L-10's and really do pass on 0.7.1 — but the
file that passes breaks again if dead code is added to it (`DEFECTS.md`
**L-11**), so this section's implicit promise, that closing L-10 would make
`threads` green on three processors, did not hold. It is left standing because
the diagnosis in it is correct and because the way it was wrong is the point.

⚠️ **Four of the 33 tests fail under `algvm`**, and `DEFECTS.md` **L-10** is
the reason — but **not** for the reason this section first gave. It was written
up here as a coroutine-and-`Close` fault of the unit's surroundings; the core
diagnosed it the same day from the machine's source as a **plain `try`**: the
VM's `Unwind` does not restore the frame's captured-cell array, so a handler
that unwinds into a frame other than the one the raise came from reads a
capture out of an empty list. ⚠️ **Pre-existing, nothing to do with level 1,
and reducible to 23 lines with no coroutine, no `finally`, no `Close` and no
library in them** — verified here on both processors. `threads.a24` is simply
the first program in this repository to stand in front of it, and nothing in
the unit was reshaped.

⚠️ **The three clues this library contributed all paid, and the eight dead
ends were correct eliminations** — every one of them either raises in the
capturing frame itself or has no capture for a handler to read. What this
library could not do was the last step, because naming `Cells` needs the
machine's source and `CLAUDE.md` puts that out of bounds. **That is the
arrangement working:** the consumer narrows and reports, the core diagnoses.

So: green on the interpreter and the compiled back end, six reference examples
correct on all three, and **"works on all three" is written nowhere for this
unit** until L-10 closes.

⚠️ **THAT SENTENCE IS WRONG TWICE AND §5c CORRECTS BOTH.** "The compiled back
end" was never the suite — L-12 means it cannot be compiled at all — and
"until L-10 closes" named the wrong condition, L-10 having closed without
making the unit green on the VM. The six reference examples on all three is the
one part that holds.

And §3's architecture warning stands unchanged: these tests exercise the
**surface**, the switch underneath is hand-written assembly, and nothing here
has run on x86-64, on Windows or on a second carrier.

---

## 5c. What 0.7.1 found, hours after v0.4.0 shipped, 2026-12-13

The core released **0.7.1** pinning library v0.4.0, closing L-9 and L-10 and
H-4's sting. Verifying that release found a bug in **this unit** that the
release had nothing to do with, which is the part of this section worth
reading.

### The suite was green because nobody had run it enough times

`./test.sh` on 0.7.1 failed one `threads` test —
`Sleep Naps On The Main Carrier And Gives Way In A Thread` — with
`Thread.WaitFor: nothing is left that could let this thread finish.`, which is
this unit's own deadlock raise. Run alone the suite passed 33 of 33. So the
first measurement was the rate:

```console
$ for i in $(seq 1 200); do algc --test threads.a24; done
8 of 200 runs failed
```

⚠️ **A 4% flake, shipped in v0.4.0, and the release's green run was one sample
of it.** Seven deliberate reds were recorded for this unit before it shipped
(§5b) and none of them was this, because every one of them asked *whether* a
property held and none asked *how often*. ⚠️ **A liveness property needs
repetition to be tested**, and that is the lesson this section exists for: for
anything whose failure is a timing coincidence, a single green run is not a
measurement, it is one trial.

### The cause: two questions about one instant, asked at two instants

`StepOnce` answers "did anything run?" and `Sleeping` answers "is anything
waiting for a clock value still ahead?". Together they are meant to partition
the unfinished threads, and `WaitFor` raises its deadlock only when both say
no. Each read `clock ()` for itself.

Instrumenting the raise to carry its own numbers out — the harness swallows a
`WriteLn` from inside a test, so the measurements went into the raise message:

```console
$ algc --test threads.a24
[ERROR] RACE skew-before=true skew-after=true gap=1.0002ms wake-minus-before=0.0002ms
```

⚠️ **`wake-minus-before=0.0002ms` is the whole bug.** `clock ()` is quantized
to a millisecond (CLAUDE.md records 0.999928 ms as the smallest observable
step), so the wake time sat **200 nanoseconds** past the tick `StepOnce` read.
It skipped the thread as not yet due; `Sleeping`, reading the clock a full tick
later, saw the time had passed and answered that nothing was sleeping; and
`WaitFor` concluded that nothing could ever let a thread finish that had a
millisecond left to sleep.

**The fix is that the instant is now the caller's**: both predicates take
`Now : Double` and each caller reads the clock once per pass. That makes the
pair exact by construction rather than by a tolerance — a thread skipped as not
due *is* a thread that is sleeping, whatever the floating-point dust does —
which is why no epsilon was added anywhere.

⚠️ **Widening the comparison would have been the wrong fix**, and it was the
tempting one: it would have made the window smaller instead of absent, and left
a unit whose liveness depended on how long a list walk took.

### Seen red before being believed, in both directions

The regression test — `A Sleeping Thread Is Not A Deadlock However Stale The
Instant` — does not wait for the coincidence. It lets a thread sleep, waits
**past** its wake time, and then asks both questions about an instant *before*
it, so a fresh reading and the caller's reading necessarily disagree and the
answers must still agree with each other. Deterministic, and it goes red the
moment the bug is put back:

```console
$ algc --test threads.a24          # with Sleeping reading the clock again
[INFO] Test: A Sleeping Thread Is Not A Deadlock However Stale The Instant . [ FAIL ]
[INFO] 1 of 34 tests failed.
```

And the fix was measured the same way the bug was: **0 of 400 runs failed**,
against 8 of 200 before.

⚠️ **One probe in this investigation was a vacuous zero and nearly fooled the
whole thing.** An instrumented copy was written to the scratch directory as
`probe.a24` and reported 0 hits in 300 runs — because a unit's name must match
its file name, so it never compiled, and the loop was counting the absence of
output from a program that never ran. ⚠️ **"It did not reproduce" needs the
same evidence as "it passed"**: the run has to be shown to be capable of the
answer it is not giving. The real file name got 13 of 300 immediately.

### What this cost the VM claim, which is L-11

The fix broke `algvm` — and so does adding dead code to the version that
passes. Three behaviour-neutral perturbations of the shipped file, one of them
an unused private function, move the VM's failure between four different tests
and two symptoms. `DEFECTS.md` **L-11** has the table and the controls.

⚠️ **So the VM gap outlived the defect that was blamed for it.** §5b and this
document's header both said the four failures were L-10's, which was true, and
read as though closing L-10 would make `threads` green on three processors,
which was not. The honest statement is narrower than either: the shipped file
passes 33 of 33 on the VM, that green is not a property of the unit, and
**nothing in the unit was reshaped to earn it or to keep it.**

### And the compiled claim was wider than what had been run

§5b and CLAUDE.md both said `threads` was green "on the compiled back end".
What had actually been compiled was never the suite. It cannot be: this unit
declares six classes inside test blocks and `DEFECTS.md` **L-12** — the core's
DEF-41 — makes a class declared in a body `Undefined variable` under the C back
end. What is true, and was measured rather than inferred, is that a **consumer**
of the unit agrees on all three processors: a `Thread` subclass at the top
level driving `Sleep`, `RunThreads`, `WaitFor`, `CriticalSection` and `Gate`
prints identically interpreted, compiled and on the VM.

⚠️ **Compiling a unit's suite and compiling a consumer of it are different
claims.** Every other unit here can do both, which is why the distinction had
never needed making.

### Both of those moved again within hours, and in opposite directions

**0.7.2 closed L-12**, so the paragraph above is already history: the suite
compiles, and the verification was to compile the one thing that could not be.
`All 34 tests passed` out of a compiled binary of this unit's own tests, no
warnings. ⚠️ **The claim got WIDER rather than narrower**, which has not
happened before in this repository — `threads` is green on the interpreter and
compiled, suite included.

**And L-11 turned out not to be what this section first said.** It is the
**machine's own collector** mis-marking — `algvm` being itself a compiled
Algol-24 program, with a collector running underneath the program it
interprets — rather than the layout sensitivity the symptom looked like. The
core diagnosed it; what was re-measured here is that `ALG_COLLECT_EVERY=0`
passes 10 of 10 where the plain run passes 0 of 10, that `ALG_POISON=1` also
passes, that `--collect 0` does **not** (it is the guest interval, and it is
the trap the core nearly reported from), and that collecting *more* often
passes. `DEFECTS.md` **L-11** carries it, including why reducing it is a waste
of effort: it moves under observation.

⚠️ **AND THIS SECTION'S OWN LESSON CAME BACK ON ITS OWN TABLE.** §5c argued
that a liveness property needs repetition rather than one run — and the first
version of the L-11 table had **one run per row**, which cannot tell a
deterministic fault from a 4% one. Re-measured at forty runs a row, every
top-level shape fails 40 of 40 and both clean rows are 0 of 40, so the rows
were right; but they were not evidence when they were written. ⚠️ **A table of
single runs is a table of anecdotes**, whichever direction each row points.

⚠️ **One row of that re-measured table was still not a measurement**, and §5d
has it: the shape was a syntax error in every one of its forty runs. The
repetition was right and the reading was missing.

## 5d. 0.7.3 made it green without closing it, 2026-12-13

**The core fixed something real and reported the defect closed.** `vm/dispatch.c`
— the C rewrite of `Vm.a24`'s `RunLoop` — had **no safe point at all**, where
the emitter puts one at the top of every compiled loop body, so the machine's
own collections fired only where a handler happened to contain a loop of its
own. That accounts for every strange thing either project measured, and fixing
it took this unit's suite to **34 of 34 under `algvm`, 0 of 100 runs failing**,
with all fourteen units green under `ALGOL24_PROCESSOR=algvm ./test.sh`.

⚠️ **AND THE DEFECT IS STILL OPEN, WHICH ONE SWEEP SHOWS.** The question worth
asking of any green that arrives with a fix is whether it is a property or a
coincidence, and here the instrument was to hand: `ALG_COLLECT_EVERY` is the
machine's own interval, so sweep it. There are intervals at which the shipped
file fails every run, 3 to 11 of its 34 tests red, with neighbouring intervals
clean — and 0.7.3's default is a clean one. ⚠️ **A default moved clear of a
fault is not a fault closed**, and `threads`' green under the VM is the same
kind of luck as v0.4.0's 33 of 33 was under 0.7.0 — which this file had already
written down as luck, about the same unit, eight hours earlier.

⚠️ **THE SWEEP'S OWN NUMBERS DID NOT SURVIVE THE DAY, AND THAT IS ITS SECOND
LESSON.** This section first said "400 to 40000", off six to ten runs a point.
Re-measured at fifteen to twenty, on the same machine and file, 300 failed 20 of
20 where it had been clean and 400 passed where it had failed every run; three
back-to-back sweeps then agreed with each other, so a point is deterministic in
a sitting and not between sittings. The core's machine disagrees about different
points again, and reported so independently. ⚠️ **An existence claim survived
re-measurement and a numeric one did not** — so the band's edges are not a
finding, they are a snapshot, and what to quote instead is the perturbation: the
shipped file 0 of 30 at the default against 30 of 30 with one top-level `var`
added. The inversion is the argument that outlives all of it: interval 1 fails
15 of 15 and interval 0 passes 15 of 15, so the fault is in **what** is reachable
rather than **when** the collector looks, and the interval was never the subject.
⚠️ **This section said "what is MARKED", and that word was the error both
projects made** — see §5e. The reachability half was right and the marking half
was an assumption; the cause was a raw pointer compared by identity, which no
marking check can see.

**What is left is the marking fault.** One added top-level declaration still
fails 100 of 100 at the default, while the identical file is 0 of 100
interpreted and 0 of 100 compiled, so the machine remains the lone outlier.
Three of §5c's remarks are now wrong and are corrected rather than quietly
dropped: collecting *more* often no longer helps (interval 1 fails, interval 0
passes, so marking is wrong rather than the rate); `--algol-loop` no longer
discriminates, both dispatch loops failing identically now that the C one has
its safe point; and the failure has stopped moving, which makes
`ALG_COLLECT_EVERY=1` plus one top-level `var` a **deterministic** reproduction
where every earlier one was statistical. Reduction still destroys it — cut to
the single failing test and the file passes 0 of 10 at interval 1 — so the
recipe is what to hand over, not a smaller file.

#### The lesson is the red mirror of this repository's own rule

⚠️ **A RED RESULT NEEDS READING, NOT COUNTING.** One row of L-11's table said a
shape failed **40 of 40**. It was a **syntax error** in all forty runs, on all
three processors: `private Dead : Integer := 0;` where `private var Dead …` is
the spelling. The counting loop scored a run as failed whenever the output held
no `All 33 tests passed` line and never read what the output did hold — so a
wrong reason for the expected answer passed the count exactly as a right one
would. The table's other rows survived re-measurement, which is luck and not
vindication.

The fix is symmetrical with the gate this repository already applies to greens:
**every shape is now admitted by the interpreter first**, on a clean
`All 34 tests passed`, before its behaviour under the processor being measured
counts for anything. `CLAUDE.md` carries it next to "a green result is not
evidence until it has been seen red", because it is the same rule from the other
side.

⚠️ **And the cheap differential beat both instruments, which is the core's
lesson and worth borrowing.** What found the missing safe point was neither the
allocation ring nor the `printf` — it was asking *which of the machine's two
dispatch loops fails*, `--algol-loop` against the default, a one-line
difference. That flag is on the installed binary and documented in `--help`, so
this library could have run that differential itself at any point, with no
access to the machine's source. **Ask which of two implementations differs
before instrumenting either.** The ruled-out list was not wasted — it is what
made the schedule sensitivity undeniable, and the schedule sensitivity is what
pointed at a loop rather than at an object — but it was the expensive route to
a question that cost one command.

---

## 5e. L-11 closed in 0.7.4, and the best argument either project had was wrong

**The cause was not a collector at all.** `closing_co` is a raw
`ObjCoroutine *` compared by **identity**; a cleanup that raises during a
coroutine's close jumps past the restore that would have cleared it, so it is
left naming a coroutine that is over. The next coroutine allocated at that
address then matches it, and its first `Yield` is told
`A coroutine cannot yield while closing.` about a close that finished before it
existed. ⚠️ **That is a symptom this file recorded under 0.7.2, before anyone
knew the cause** — and the test that finally named it,
`Enter Is Refused Where Nothing Could Release The Section`, is the one that
raises out of a held section, which is the path. `Quiesce` closing a thread
that still holds a lock is what left the pointer dangling.

**`threads` is now claimed on all three processors, on 0.7.4.** The sweep is
clean at fourteen collection intervals at 20 runs each, the perturbation that
failed 100 of 100 on 0.7.3 is clean at every one of them, four further
added-declaration shapes are clean, a second sitting is clean, the compiled
suite is 40 of 40, and the red control fails 5 of 5. One red in about 1,150
runs, and it is §5's new Fault 4 rather than the language. ⚠️ **The claim is
0.7.4's and not the floor's** — below it this unit is red under `algvm`, or
green by luck.

### The inference that was sound, and the conclusion that was not

⚠️ **THIS IS THE MOST USEFUL THING IN ANY OF THESE SECTIONS.** The argument this
library contributed — that collecting at *every* safe point fails while
collecting *never* passes, so the rate is innocent and reachability is at fault
— is correct, and the core adopted it as its next instrument. The conclusion
both projects then drew from it, that **marking** was at fault, does not follow.
A raw pointer compared by identity is a reachability fault that no marking check
can see, and `ALG_POISON=1` hid it perfectly for a reason that should have been
a warning in itself: a **withheld body cannot impersonate anything**, so
poisoning exonerates far more than marking. What settled it was a checker asking,
after marking and before sweeping, whether any live container still named an
unmarked object — complete, across sequences, cells and instances, on the
failing run. Marking had been correct throughout.

⚠️ **So the step from "not the rate" to "therefore the marker" was never argued.**
It was assumed, because a marker was the only mechanism either project had in
view, and it felt like the strongest available argument — which is exactly what
stopped both of us looking for the thing it did not cover. **Name the step from
"not X" to "therefore Y", and ask what else sits in the gap.** `CLAUDE.md`
carries it as a general rule beside the two about evidence.

### And the verification rule this cost three releases to learn

⚠️ **THE SWEEP THAT FINDS A SCHEDULE-SENSITIVE DEFECT IS THE SWEEP THAT MUST
CONFIRM ITS FIX.** 0.7.3 was verified at the default interval only, which is the
one measurement that could not see what remained, and that is the whole of how a
wrong close got out — on both sides, since this library accepted the green for
long enough to write it down. Where a fault moves with the allocation schedule,
a green at one schedule is not evidence; and a second sitting is part of the
check, a point's verdict having proved deterministic within a sitting and not
between sittings.

⚠️ **One more thing shipped alongside, and it is the cleanest evidence either
project produced.** `prism`'s safe-point placement change only became shippable
once this was fixed: with the fault live it moved the default **into** a failing
band, green on their workload and red on this library's from one change. A
reachability fault makes every scheduling change a lottery, which is why none of
the three earlier accounts could be made to hold still.

---

---

## 6. What is still open

1. ~~**The release number of the `for … in` variable fix.**~~ **Answered:
   0.6.0**, the same release as `finally`, and verified here — `11 22 33` on
   both processors where `algvm` gave `13 23 33`. It needs no row of its own in
   the floor table: `threads.a24` will want **0.7.0** for the coroutine
   built-ins, which is the higher number, and no other unit uses either.
2. **Whether a yielding `Exec` is wanted at all**, which §4's second constraint
   makes a design question rather than an addition. It is what level 2 needs
   from `dos` and it is what exposes the argument vector.
3. **The serializer**, unchanged and unrelated except in sequencing.
   `NOTES-REFLECTION.md` §5 argues for building a `tasks` unit first and letting
   its framing decide the wire format. ⚠️ **That argument now has to be
   re-made**, because a tasks unit over *spawned programs* and one over
   *language threads* do not frame a payload the same way, and the second is
   what is coming.

---

## 7. Level 3 — carriers, assigned 2026-12-14, and the one primitive it waits on

⚠️ **The user assigned this directly, and the route matters rather than being
a formality.** The core first relayed it as "level 3 is yours to build now",
which is the shape §3 already refuses: a peer cannot name this library's
surface, and the core has no standing to hand over authority its user has not
given it. Nothing was built on that message. The user then named it, and
restated the division in terms neither project had written down this plainly:

| | |
| --- | --- |
| **core** | what no one else can do — syntax and runtime. Algol-24 wherever it can, C for the runtime, and ⚠️ **no shims at all**. It builds **only what it needs to use itself**. |
| **this library** | everything a consumer could write, **shims included** — as *reusable* solutions, so that no project reinvents carriers. Java's collections to the core's language. |

⚠️ **Two consequences that settle things which read as preferences.**

- **Carriers are this library's because the core does not use them**, not
  because they are easy or peripheral. The same test put `Thread` here.
- ⚠️ **A unit moves INTO the core if the VM ever uses it.** So the boundary is
  about who consumes a thing, not about how hard it is — and a unit here is
  one re-use away from changing hands. That is an argument for building these
  as though the core might adopt them, which is the opposite of building them
  to fit this repository's conveniences.

### What 0.7.7 gives, measured here rather than quoted

All six briefed primitives are present in both installed binaries — checked
with `nm`, the instrument that caught 0.7.6 shipping them with the switch off,
and with three names that cannot exist scoring 0 so the count discriminates.
⚠️ **The guard was then seen RED before the green was believed**: a probe built
with plain `cc -std=c11 -O2 -DALG_FFI` answers
`Uncaught: Carriers are not available in this build.` with exit 70, and the
same probe with `-DALG_CARRIERS -lpthread` answers its slot. So
`alg_carrier_enter` is inside the guard now, which is precisely the 0.7.6 fault.

⚠️ **`alg_carrier_blocking` is a SILENT NO-OP in a build without carriers,
where `alg_carrier_enter` RAISES, and that asymmetry is load-bearing for this
library.** Measured on a hand-built program: `blocking (1)` and `blocking (0)`
both return and the program exits 0. This is what lets the mandatory wrapper
below be written **unconditionally** in five shims — no `dlsym` probe cached
per shim, no `#ifdef`, and no shim of this library's breaking a consumer's
hand-built program. Had it raised, every blocking call here would have needed
a run-time test around it.

### ⚠️ What it does NOT give, and why exporting more symbols would not fix it

**No Algol-24 work can cross the FFI boundary.** The primitives let a shim make
a pthread, give it a record the collector can reach, and declare when it blocks.
They do not let it be told *what to run*. What crosses into C is numbers, text,
Buffers and Pointers; a procedure is not one of those and neither is a
coroutine.

⚠️ **A declaration naming one COMPILES, and that is worth nothing.**
`procedure Hand (Work : Coroutine); external …` is accepted — so is `Any`, so
is `Pointer` — but against a C signature that is [FUN-014] undefined behavior,
which is hazard **H-1** in `DEFECTS.md` and the reason `graph` stopped
hand-copying twenty-four SDL prototypes. A plausible wrong pointer that works
on macOS today is exactly the failure H-1 describes. **Nothing here will be
built on that experiment.**

Separately, and smaller: a shim under the **interpreter** cannot reach any
entry point that enters Algol-24. Measured with `dlsym (RTLD_DEFAULT, …)` from
a shim, which is the search a bare `external` performs, with a bogus name as a
negative control throughout:

| symbol | `algc` | `algvm` | compiled |
| --- | --- | --- | --- |
| `alg_carrier_enter`, `alg_carrier_blocking`, the three interlocked calls | yes | yes | yes |
| `alg_carrier_park` | yes | yes | yes |
| `alg_carrier_stop` | **no** | yes | yes |
| `alg_coroutine_resume`, `alg_coroutine_done`, `alg_invoke`, `alg_call` | **no** | yes | yes |
| a name that cannot exist | no | no | no |

`nm -gU algc` exports ten symbols in all; `algvm` exports the whole runtime
because the machine is itself a compiled Algol-24 program, and a compiled
binary links the runtime in. ⚠️ **So two processors of three could host a
shim-driven carrier and the tree-walker could not** — and this repository does
not claim a unit on fewer than three.

⚠️ **`alg_carrier_park` AND `alg_carrier_stop` ARE INTERNAL, AND REACHABILITY
IS NOT AN OFFER.** Both were found by measurement rather than briefing and the
core answered on 2026-12-14 that neither is contract. `alg_carrier_stop` is not
a function at all — it is a `volatile int32_t` that the safe point reads, and
it answers to `dlsym` wherever the whole runtime is linked because `dlsym`
finds **data** symbols too. `alg_carrier_park` carries external linkage only
because `alg_safe_point` is `static inline`, so every translation unit of
generated C calls it. ⚠️ **Calling either from here would park outside a safe
point**, where a carrier's roots and holds are mid-expression and the
collector's assumption that every live value is reachable does not hold. The
contract is the six briefed. **The general lesson is the one this table was
built to find: a symbol a shim can resolve says nothing about whether it may be
called, and the probe above cannot tell the two apart.**

⚠️ **The ask made of the core is therefore NOT "export more symbols".** That
would make the runtime's internal ABI a public contract it could not then
change, and this library would be reaching into it rather than calling
something designed. What was asked for is one narrow handover primitive that
pairs with a shim written here — the shim makes and joins the thread and calls
`alg_carrier_enter` on it; the core supplies the means of giving that thread
its work. Everything above it — the runnable queue, the distribution policy,
the `Carrier` surface and its semantics — is this library's, which is what §2
says and what keeps `Thread` durable across the level change. The alternative put to the core — that carrier creation become a built-in
taking a procedure the way `Coroutine (Body)` does — was **declined, and
explicitly**: that would pull thread creation into the core's C for no reason
but convenience, where a shim can do it and therefore the core must not. So the
line falls **between making an OS thread and making guest code run on it**.
Thread creation is this library's; the handover is the core's; the queue, the
policy and the `Carrier` surface above them stay here.

### The handover's shape: an opaque Integer handle

Answered 2026-12-14. The FFI carries an Integer, so that is what the work
becomes at the boundary: the core parks the coroutine in a table of its own and
answers a handle; the shim's thread, having called `alg_carrier_enter`, calls a
resume primitive with that handle and is told whether the work finished.

⚠️ **Nothing about the Value representation crosses, which is the whole
argument for preferring this to exports.** `CLAUDE.md` already records what
giving C a stable name to call costs — it froze the
`Value **cells, Value *args, int32_t count` convention, which had been private
and had changed before, and that was the price of **two** names. `alg_invoke`
and `alg_call` would freeze the Value representation itself. One primitive
added deliberately is cheaper than the runtime's insides made public, and it
reaches `algc` by the same annotation the six already use — so the
interpreter's ten-symbol limit stops being a problem without anything being
widened.

### The three names, agreed 2026-12-14 and being built — not yet shipped

⚠️ **Status: the core's user has cleared it to be built; nothing is in a
release and one name is still being argued.** Written here as what was agreed
rather than as a citation, the same way the rest of this file treats the core's
documents.

| | |
| --- | --- |
| `Handoff (Work : Coroutine) : Integer` | a **built-in**, because the FFI cannot carry a Coroutine — which is the whole reason the primitive has to exist. Parks the coroutine and answers an opaque handle. ⚠️ **Its table is a COLLECTOR ROOT, and that is the part nobody else can do**: a parked coroutine is reachable from no guest variable while the shim holds only an integer, so without the core marking it the sweep would take the work out from under the queue. |
| `C.Raised` | a Coroutine member answering the value that escaped the body. Adds no state — `ObjCoroutine` already carries it and `alg_coroutine_resume` re-raises from it in the guest. A C-side resume cannot re-raise, there being no guest context to raise into, so the value stays where it lives and the member exposes it. |
| `alg_carrier_resume (handle) : int32_t` | `ALG_EXPORTED`, called by this library's thread after `alg_carrier_enter`, and resuming on the **calling** carrier. `0` yielded, `1` finished, `2` raised. |

⚠️ **`Raised` IS OBJECTED TO ON CORRECTNESS GROUNDS RATHER THAN TASTE, and the
objection is this repository's own falsey set.** It sits beside `Done`, and
`Done`, `Finished` and `Terminated` are all Booleans on this surface — so
`if C.Raised then` reads as "did it raise" and would be **wrong**, `raise`
carrying any value and `nil`, `False`, the Integer `0` and an ordinal-0 enum
member all being falsey. `raise 0` would be read as no raise at all, and one
test here exists precisely because a raise carries a class rather than a
String. The status code already answers *whether*, so the member only ever
carries the value and its name should not be able to read as a predicate.
`Failure` is what `Thread` already calls this exact value, so matching it costs
nothing and gives the two layers one word.

### ⚠️ ALL THREE NAMES ARE SUPERSEDED, 2026-12-14, AND THE BLOCKER MOVED

The table above is kept rather than corrected, because what killed it is a rule
this file already carries and neither project thought to apply: **three
processors keep three different currencies, and only one of them is the C
stack.**

`alg_coroutine_resume` exchanges the runtime's execution record — roots, holds,
frames, renders. It does **not** exchange the machine's ten arrays, which
`Vm.a24` swaps in its own `Resume`, nor the tree walker's environment, which
`Switching`/`Switched` swap. A resume driven from C goes around both. The core
measured it: a local of `main`'s came back holding another value's bytes,
`main list : main list :` at length 12, under the machine, **silently**, with
`ALG_POISON=1` not naming it.

So the shape changed, in this library's favour:

| | |
| --- | --- |
| a carrier starts **guest** code | `alg_carrier_call (handle)`, `0` returned, `2` raised |
| resuming is the **guest's own** | the carrier loop writes an ordinary `Co.Resume ()`, in the processor's own terms |
| a raise never crosses C | so it is caught with an ordinary `try`, and `Failure` is **withdrawn** — this library does not need it |

⚠️ **AND THE BUILT-IN IS WITHHELD, WHICH IS THE PART TO PLAN AROUND.** Parking
needs a guest-side name, the work being a callable no `external` can take. The
core built `Handoff`, measured it, and **took it out again**: it worked compiled
while refusing under the machine and the tree walker, and a name meaning
different things in three processors is the divergence their corpus exists to
refuse. That is the same fault as a green that cannot fail, one layer up — it
reads as support in every report either arrangement produces.

⚠️ **So the blocker is no longer the handover. It is PER-CARRIER STATE IN TWO
PROCESSORS**, the machine's ten arrays and the tree walker's environment being
one set per process. Until that moves, **a carrier runs compiled work and
nothing else.**

### ⚠️ COMPILED-ONLY BLOCKS THE UNIT, AND THE REASON IS THE HARNESS RATHER THAN THE CLAIM

Asked directly by the core whether compiled-only would do for now, and answered
**no**, with the machine's half made the priority rather than the next thing in
order.

`algc --test` **is** the tree walker. The suite is the only instrument this
repository has, full unit test coverage of the methods named is the standing
expectation on every assignment, and `./test.sh` runs interpreted with
`ALGOL24_PROCESSOR=algvm` as its second pass. There is no compiled-only test
path here and no honest way to add one. ⚠️ **So a unit that runs only compiled
cannot be SEEN RED**, and what it would ship is a green that was never readable
— which makes compiled-only not a narrower claim but no measurement at all.

Two processors short, not one. The tree walker's environment matters as much as
the machine's arrays, because that is where the tests live.

### ⚠️ THE RELEASE CASE IS NOT HYPOTHETICAL — `WaitFor` ABANDONS A COROUTINE TODAY

The core asked whether the queue ever needs to abandon a parked handle without
resuming it to completion, since that would need a fourth name. It does, and
the path is already written and already tested: `Thread.WaitFor` on a
terminated thread whose body will not finish calls the private `EndNow`, which
calls `T.Co.Close ()`. `Terminate`'s doc comment promises it — "a body that
never polls is ended by `WaitFor`, which closes it so that the cleanups still
run." At level 3 that is a close of a coroutine parked under a handle, after
which a resume of that handle is **L-11's shape again**.

**Asked for as a rule rather than a fourth name: closing a parked coroutine
frees its slot.** Three reasons, and the third is the one that decides it:

1. Nothing in `threads.a24` changes, which matters because `EndNow` is the
   function L-11's regression test exercises.
2. Two names cannot be mis-ordered. With an explicit release there is a
   close-then-release and a release-then-close, and one of them is wrong.
3. ⚠️ **A cleanup may RAISE during the close** — [STM-025], and that raise
   *replaces* the close; `EndNow` catches it and records it against the thread.
   An explicit release would be jumped past by that raise, leaking the root in
   exactly the case where the program is already in trouble. **That is L-11's
   own cause**: a raise through a close skipping the restore that should have
   run. ⚠️ **A release that only happens on the happy path is the bug this
   project spent three releases on.** Inside `Close` it cannot be skipped. If
   the explicit name is taken anyway, the call goes in a `finally` and that
   subtlety gets written down rather than assumed.

### ⚠️ A parked thread must be owned by exactly one carrier, and that race is ours

The rule above does not cover closing a coroutine another carrier is *currently
inside*. That is not the core's problem but this queue's: a per-thread state
word — queued / running / finished — compare-and-swapped between the waiter and
the carrier, so that `WaitFor` cannot close one that is mid-resume. ⚠️ **This
is what the interlocked three and the shim-owned eight aligned bytes are
actually for**, and the fact that the cell requirement and this race answer each
other is the best evidence so far that the shape is right.

### What is proven today: registration, on all three processors

The half of carriers that is this library's needs nothing further from the
core, and was measured rather than assumed. A shim here makes a pthread; that
thread calls `alg_carrier_enter` and is answered **slot 1** where the main
thread holds 0; it declares itself blocking for the whole time it is idle,
since ⚠️ **a thread running no guest code reaches no safe point at all**, so
declaring it running would be a lie the collector waits on. The guest then
allocates 20,000 Buffers collecting at every safe point.

Swept rather than run once, a liveness property needing repetition: four
collection intervals including 0 and 1, 20 runs each, on `algc`, `algvm` and a
compiled binary — **240 runs, 240 passes, 0 hangs**, byte-identical output
three ways.

⚠️ **THE REGISTRATION RESULT STANDS AND THE SWEEP DOES NOT: those four
intervals were ONE interval measured four times.** `ALG_COLLECT_EVERY` is read
inside the runtime's tick-over, which runs only once the **default 100,000**
threshold is crossed, so an override below it does nothing at all — the core's
finding, and this churn is 20,000 Buffers. Measured here rather than taken on
trust, compiled, 50 runs a point:

| | `EVERY=unset` | `EVERY=1` |
| --- | --- | --- |
| N = 20,000 | 0.12 s | **0.12 s** — identical to the centisecond, three passes |
| N = 150,000 | 0.62 s | **5.26 s** — 8.5×, so the knob is live there |
| N = 400,000 | 0.03 s | 0.59 s — single run, 20× |

So 240 runs is 60 runs of one configuration, three ways. What is proven is that
a shim-made pthread registers and the program completes; the **collection** half,
which was the whole reason for sweeping intervals, was never exercised.

⚠️ **AND WALL CLOCK IS NOT AN INSTRUMENT FOR THE INTERMEDIATE POINTS EITHER.**
`EVERY=100` is indistinguishable from unset at every size tried — 0.01/0.01 at
150,000 and 0.03/0.03 at 400,000 — where the core's own counter reports 3,001
sweeps against 4. Timing therefore proves only that `EVERY=1` is a different
schedule. ⚠️ **A point in a sweep owes an admission gate saying the knob
moved**, which is `DEFECTS.md` L-11's table read in the other direction: there a
red was counted without being read, here a green was counted without the knob
being known to turn.

⚠️ **AND THE RED CONTROL HANGS, WHICH IS WHAT MAKES THE WRAPPER LOAD-BEARING
RATHER THAN CARGO-CULT.** The same program with blocking undeclared hangs on all
three processors, killed at 30 s. The core's warning was "no diagnostic, no exit
code, nothing to grep"; measured here it is worse — ⚠️ **there is NO PARTIAL
OUTPUT EITHER.** The program prints a line *before* the carrier is started and
that line never appears, stdout still being buffered when the process is killed.
So the natural first instinct — add prints and find where it stopped — produces
nothing at all.

⚠️ **That red stays a measurement and does NOT become a test.** A test that
hangs takes `./test.sh` with it and the suite has no timeout, which is the same
call `crt` makes about needing a tty. It is recorded here instead, which is what
this section is for.

### ⚠️ THE QUEUE MUST NOT ASSUME A HANDLE IS PORTABLE BETWEEN CARRIERS

The core has **not measured** whether a coroutine suspended on one OS thread
can be resumed on another at all, and says so rather than promising it. The
hazard it names is thread-local storage across a stack switch: a compiler may
hoist a TLS address into a register before the switch and use it after, so a
resumed body reads the **originating** thread's record while running on this
one. Every per-carrier thing 0.7.6 added — the free lists, the text heap, the
four caches — is thread-local, so if the hazard is real here it is real in the
places hardest to see, and ⚠️ **it would present as a wrong answer rather than
as a crash.** A spike under `ALG_POISON=1` and `ALG_TEXT_CHECK=1` is being run
before any of it reaches the runtime.

⚠️ **So migration is a POLICY here and not a premise, and that is a design
decision taken now because retrofitting it would be expensive.** The queue is
built as **one deque per carrier with stealing as a switch**, not as a shared
runnable queue every carrier pulls from:

- if a handle turns out to be portable, stealing is enabled and the deques
  balance;
- if TLS-across-switch bites, stealing is disabled, each carrier drains only
  what it created, and **affinity becomes this library's to own** — which the
  core has already said is where it would land.

Both answers are the same data structure with a different policy, where a
shared queue would have had to be rewritten. ⚠️ **This is the 0.7.3 lesson in
its general form**, which the core put well: a green run at one schedule is not
a property. A queue designed around free migration, validated on a machine
where the hazard happens not to fire, would be a claim rather than a
measurement — and the failure it hid would be a wrong answer in a background
task, which is the worst shape available.

### ⚠️ MIGRATION MUST BE REFUSABLE PER THREAD EVEN IF IT WORKS PERFECTLY

A decision that holds under **both** answers to the core's measurement, and so
is worth taking before it comes back. §4 already names four units that cannot
leave one carrier — `graph`, `crt`, `sound` and `random` — and those are not
collector questions:

- SDL requires rendering on the thread that created the window, and Cocoa
  requires the main thread. A thread **stolen** mid-flight and resumed
  elsewhere would then call SDL from the wrong one, which SDL documents as
  undefined rather than slow.
- `random` is worse because it is silent. Two carriers drawing from one stream
  interleave it and seed-determinism dies — and that determinism is a
  **documented** property of this library, measured bit-identical over 4000
  draws across four seeds when `randomffi.c` took the generator over. It would
  not crash; it would answer different numbers for the same seed.

⚠️ **So a free-migration result does NOT mean free migration.** Stealing has to
be refusable for a given thread whatever the TLS answer turns out to be, which
means the `Thread` surface needs a way to say "this one stays where it is"
under either outcome. That is the one piece of the level-3 surface that can be
designed now rather than after the measurement, and ⚠️ **it is required for
correctness rather than offered as a tuning knob** — the opposite of how an
affinity setting usually reads.

What cannot be designed yet is the rest of it. If work migrates, the carrier
count is the only knob a consumer needs; if it cannot, which carrier a thread
runs on becomes visible to the consumer and the surface has to let them choose.
Those are different surfaces, so the rest waits rather than being designed
twice.

### ⚠️ The interlocked cell will not be a Pointer this library hands out

The core's note says the cell must come from a shim of ours because a Buffer is
not a foreign type. Buffers *are* foreign types here — `fileffi.c` fills a
caller-owned one — so the reason stands on firmer ground than that: a Buffer
carries no alignment guarantee, and an atomic cell's address has to outlive
every call made against it.

But `CLAUDE.md` forbids **any** foreign function here answering a pointer, from
H-2 — a String returned from C borrows its bytes. So the cells live inside the
shim and are addressed **by index**, with no address ever crossing, following
`sound`'s own precedent: `soundffi.c` owns `clips[MAX_CLIPS]` and `LoadSound`
answers a slot, `-1` when the table is full, and the unit raises on it. That
satisfies the core's requirement without putting a raw address into Algol-24,
and it guarantees the eight-byte alignment a Buffer would not.

### The blocking audit: nine sites in five shims, and why it is not optional

The core is blunt that `alg_carrier_blocking` is mandatory and that the failure
mode is a **hang with no diagnostic** — a carrier blocked in C is counted as
running, so a collection waits for it to park and it never does. ⚠️ **This is
wider than `threads.a24`.** Every one of these is a foreign call this library
already ships that a carrier could be sitting in:

| shim | call | how long it can block |
| --- | --- | --- |
| `crtffi.c:296` | `read (0, &c, 1)` on the tty | **unbounded** — until a key is pressed |
| `dosffi.c:629` | `waitpid` | **unbounded** — until the child exits |
| `fileffi.c:340, 595, 663` | `fread`, and `fopen`/`opendir`/`readdir` | unbounded on a pipe or a slow device; brief on a regular file holding still — the distinction `ReadAll` already paid for |
| `soundffi.c:84` | `SDL_LockAudioDevice` | until the audio callback lets go |
| `graphffi.c:150` | `SDL_RenderPresent` | up to a frame, on vsync |
| `graphffi.c:104` | `SDL_Init` | a display or audio device opening |
| `graphffi.c:245` | `SDL_Delay` | the duration asked for |
| `crtffi.c:308` | `nanosleep`, the `ReadKey` poll | ten milliseconds |
| `threadsffi.c:47, 55` | `nanosleep` | up to a day, by its own clamp |

⚠️ **The bounded ones are not exempt.** A ten-millisecond nap is thousands of
safe points, and a collection waiting on it waits the whole nap — the question
is not whether a call blocks forever but whether it reaches a safe point, and
none of these does.

⚠️ **And this is NOT the same list as §4's.** §4 names the calls a *virtual
thread* must not sit in, which is a liveness question about one carrier and is
answered by `Yield ()`. This is the list a *carrier* must declare, which is a
collector question, and it is longer: `SDL_RenderPresent` and
`SDL_LockAudioDevice` appear here and not there, because blocking the whole
program for a frame was never a scheduler problem.

---

### ⚠️ MAIN IS A CARRIER NOW, SO `threads` IS IN SCOPE FOR THE BLOCKING RULE

The core put the main execution on the roster on 2026-12-14, which it had not
been — so `carriers_running()` undercounted, a collection from a carrier stopped
nobody, and their own undeclared-blocking control could not go red. Two symptoms
from one cause.

What it changes here is the contract rather than the code: **a blocking call on
the main thread must now declare itself**, where before main was uncounted and
got away without it. So `Thread.WaitFor`'s nap and the other eight audited sites
stop being a carriers-only concern the moment anything in the same process
enables carriers. It is also the stricter reading, and the kind of change that
would otherwise arrive as this library's suite hanging.

⚠️ **AND A SHIM CANNOT BE BUILT PER PROGRAM, WHICH NEARLY MADE THAT
UNIMPLEMENTABLE.** `build.sh` builds `lib*ffi.so` **once**, knowing nothing
about the consumer; `-DALG_CARRIERS -lpthread` is what a *program* adds, at a
different build step. So `libthreadsffi.so`'s nap cannot be compiled
conditionally on whether its consumer wanted carriers, and the declaration has
to be safe with carriers off or every shim needs a runtime probe.

Measured, and it comes out in this library's favour: `nm` finds
`_alg_carrier_blocking` in a binary compiled **without** `-DALG_CARRIERS`, and a
shim calling it answers correctly under the interpreter, the machine and both
compiled builds. ⚠️ **Red control first** — the same shim with the symbol
renamed dies on all of them. So the switch governs **behaviour and not
presence**, and a once-built shim may declare blocking unconditionally.

### ⚠️ `-undefined dynamic_lookup` BUYS THE LINK AND SELLS THE DIAGNOSTIC

The flag this library needed for its first shim to reach a runtime symbol has a
cost worth knowing before nine sites depend on it. A **mis-named** runtime
symbol does not fail at load; it fails at the **call**, with
`dyld: missing symbol called` on stderr, **exit 134** (SIGABRT), the symbol not
named in the program's terms, and ⚠️ **stdout EMPTY** — the `WriteLn` that ran
before the call dies buffered, exactly as the undeclared-blocking hang does.

So a mis-named *runtime* symbol is strictly worse diagnosed than a mis-named
*shim* symbol, which the FFI reports properly as `No foreign symbol`. What
catches it here is this repository's existing rule that every `external` gets a
test asserting a known value: such a test **aborts** rather than failing, and
the suite reads an abort as red, no `All N tests passed` line being printed.

### The blocking declaration is in: thirteen calls in five shims, probed rather than linked

Written 2026-12-14, after the core confirmed that the unconditional declaration
is intended and that `alg_carrier_blocking` is present in every build and does
nothing without carriers — with a comment beside its definition naming these
five shims and saying not to symmetrise it. Only `enter` can lie about what it
did, so only `enter` refuses.

⚠️ **THE AUDIT SAID NINE AND THE REAL NUMBER IS THIRTEEN, because the first
pass grepped for the POSIX names.** `nanosleep|read (|posix_spawn|SDL_Delay`
cannot see `Sleep`, `ReadFile` or `WaitForSingleObject`, and `crtffi.c` and
`dosffi.c` each carry a whole second implementation behind `#ifdef _WIN32`.
**A `#else` arm is invisible to a grep for the names in the `#if` arm**, and on
this host only one of the two ever compiles, so nothing would have shown it.

| | declared |
| --- | --- |
| `crtffi.c` | POSIX `read` and `nanosleep`, **and** Windows `ReadFile` and `Sleep` |
| `dosffi.c` | `posix_spawn`, `waitpid`, **and** Windows `WaitForSingleObject` |
| `fileffi.c` | both `fread`s into a guest Buffer, and the copy loop wrapped whole — so its `fwrite` is covered too, a tenth call the name-based audit missed for the same reason |
| `graphffi.c` | `SDL_Delay` |
| `threadsffi.c` | the nap, both branches |

**Probed, not linked, and the reason is the floor.** Each shim carries its own
private `alg_blocking`, resolving `alg_carrier_blocking` through
`dlsym (RTLD_DEFAULT, …)` — `GetProcAddress` on Windows — and no-opping when it
is absent. A copy per file rather than a shared header, the same call this
repository already makes about `crt` duplicating `graph`'s constants. Four of
the five sit at a 0.1.6 or 0.6.0 floor, and an undefined `_alg_carrier_blocking`
would stop them loading against every release older than the primitive — a floor
paid so that a terminal program that beeps can declare a nap it will never make
from a carrier, which fails this repository's own consumer-visible-benefit test.
The core withdrew the direct call on that argument.

Two things fall out, and the second was not the point of the choice:

- A probed symbol is **not** an undefined one, so these five need no
  `-undefined dynamic_lookup` and therefore cannot acquire that flag's mid-run
  `missing symbol called` with an empty stdout. The flag stays needed for the
  carriers shim alone, where `alg_carrier_enter` must fail **loudly** — which is
  the core's own asymmetry argument arriving from the other end.
- `dlsym` is never undefined in practice however it is linked, because whatever
  loaded the shim did so with `dlopen`.

⚠️ **ONE VARIABLE CARRIES THE WHOLE HANDSHAKE AND IS NEVER LEFT NULL ONCE
RESOLVED.** A reader sees either NULL, and probes again harmlessly, or a pointer
it can call. A separate "have we looked yet" flag would need ordering between
two writes, and a reader seeing the flag before the pointer would skip the
declaration and **hang** — the one failure this code exists to prevent,
reintroduced by the bookkeeping meant to make it cheap. The same shape as a
release that only happens on the happy path.

### ⚠️ WHAT THAT CHANGE IS ENTITLED TO CLAIM IS THAT IT DOES NOTHING

The thirteen wrappers **cannot be seen red in either direction today**, and
saying so is part of shipping them. The hang needs one thread blocking
undeclared while another wants a collection; the only thing reaching a safe
point is guest code, which today only main runs — so main napping undeclared
stalls nobody, and a carrier cannot reach a library shim at all while it runs no
guest code. There is no positive test to write until the core's two processors
land.

So the claim is **inertness**, which is measurable and was measured: the whole
suite, both processors, captured before the patch and after, and
**byte-identical** — 14 units, `reference: 127 examples run, 0 wrong`,
`example: 24 lines, identical interpreted and both ways compiled`, twice. The
build stamp is what makes that green mean anything: `test.sh` refuses to run
unless the resolved shim's stamp matches the sources, and it matches the patched
ones, so the suite ran against this C and not an installed snapshot. All five
also cross-compile for Windows with mingw-w64 at `-Wall -Wextra`, **0 warnings**,
and the object file references both `WaitForSingleObject` and `GetProcAddress`,
which is the gate proving that branch really compiled rather than being skipped.

⚠️ **AND THE ABSENT PATH'S FIRST GREEN WAS UNREADABLE, WHICH IS THE LESSON
WORTH KEEPING.** Two shims, one resolving the primitive and one with the symbol
name mangled, both napped and neither hung — and that proved nothing, because a
build that declares blocking and a build that silently takes the no-op path are
indistinguishable from outside. Both are "it worked". The scratch copies now
carry a reporter answering which branch the probe took:

```console
before any nap:  present -1  absent -1   (-1 = never looked)
nap 20 answered 20 and 20
after the naps:  present  1  absent  0   (1 = resolved, 0 = not there)
```

Lazy before the first call, genuinely resolved in the real shim, genuinely
no-op in the other, on the interpreter and the machine alike. The reporter stays
out of the shipped shims, being test-only surface.

### ⚠️ NON-MOVING IS A PROPERTY THIS LIBRARY NOW DEPENDS ON, AND THE DECLARATION IS WHAT CREATED THE QUESTION

Two of the thirteen sites hold a raw pointer into a guest Buffer for the
duration of the call — `alg_libfile_read_into` and `alg_libfile_read`, both
reading straight into `into`. Before the declaration they were safe **by
construction**, because the collector waited for the thread. Declaring blocking
lets a collection run concurrently, so the hazard is created by the fix rather
than inherited: a raw pointer, correct when taken, invalid after a collection,
is `DEFECTS.md` L-11's exact shape, and `ALG_POISON=1` would hide it the same
way.

The core checked the collection paths rather than reasoning about them, and the
answer is a contract rather than a current fact: a body's address is **stable**
across a collection, because `alg_buffer_bytes` is in `algol.h` and generated
code calls it, so every foreign call taking a Buffer already hands C a raw
interior pointer and a moving collector would invalidate all of them at once.
The word in the sweep that would worry a reader — "sweep and compact" — is about
the **registry**, an array of pointers from which released entries are removed so
a collection costs O(live); the bodies it points at do not move.

⚠️ **Two things DO move or free those bytes, and neither is a collection.**
`buffer_reserve` reallocs when something appends past the capacity, and `Free`
releases them outright. Neither is changed by the declaration, and both are an
**ownership** question rather than a collector one — one owner at a time, which
is the same answer the queue's state word already gives. A program calling
`Free` on a Buffer a shim is reading into is the identical hazard with no
carrier in it at all.

### `carrier var` — asked about the exposure, and withdrew the question

The core's intent is a context-sensitive `carrier` before a top-level `var`,
the way `extension` is permission rather than a new kind of declaration: an
ordinary global to every processor but the C back end, which is sound precisely
because the other two cannot run two carriers anyway. The spelling is right and
was not argued with — it names the owner, and the owner is the whole content of
the feature.

What was argued is the **exposure**, because per-carrier is not per-thread: a
virtual thread that migrates reads a different copy, so a guest reaching for
`carrier var Depth : Integer;` to hold thread state would be silently wrong, and
this library already requires migration to be refusable per thread for exactly
that family of reasons. The core kept it public on a better argument: **the
parser accepts it, so it is language, and language the specification does not
describe is worse than language it warns about** — a magic internal marking
honoured only for the machine's own source would be an undocumented dialect.
What changed is the rule's content rather than its existence: [VAR-019] will say
outright that the copy belongs to the carrier and that nothing a thread owns
belongs in one. That reaches more people than a note here would.

The demand behind it is measured rather than speculative: `vm/Vm.a24` keeps
**eighteen** module-level variables that have to be per-execution, and making
them per-carrier costs **+4.4%** on `Fib (27)`, where this repository's own
figure for six thread-locals had been +16%. ⚠️ **The microbenchmark that priced
it said all three candidates were identical and was worthless**: with no call in
the loop the compiler hoists every thread-local lookup out of it, so the
instrument could not tell them apart. The real machine was the only thing that
answered — the same point as the suite being this repository's only instrument,
one layer down.

### ⚠️ `Handoff` IS IN THE LANGUAGE AND IS NOT IN THIS REPOSITORY, WHICH IS THE WHOLE OF TODAY'S POSITION

Two of the sections above are superseded, and are kept rather than corrected.
The built-in that was **withheld** is in, as `Handoff (Work) : Integer`
[RT-040], answering an opaque handle that is never 0 so that a cell holding
none cannot name the first thing parked — and **parking is uniform on all three
processors**, which is what the earlier reading had wrong and what let it ship.
Whether a carrier can *run* the work is the runtime's business, and no program
can provoke the difference from inside the language, a carrier coming from
outside it.

And the blocker that section named — per-carrier state in two processors — was a
prerequisite finished early rather than the gate. The machine **has** it,
eighteen variables and `carrier var` at +7% on `Fib`, and still refuses:
`alg_carrier_call` runs the work through `alg_call`, which runs what the *host*
can call, and a callable is a `VmClosure` under the machine and an
`ObjFunction` under the tree walker, both guest instances of those processors'
own classes. ⚠️ **So each processor needs ITSELF to run its own work**, and what
remains is an entry hook per processor rather than state — the shape
`alg_answer_close` already uses, a callback registered at start-up that
`alg_carrier_call` prefers when present.

⚠️ **NONE OF IT IS REACHABLE HERE, AND THAT IS A MEASUREMENT RATHER THAN A
COMPLAINT.** Taken 2026-12-14 against the installed 0.7.7, which is the only
release in the Cellar:

| | |
| --- | --- |
| `var H := Handoff (Work);` | `Uncaught: Undefined variable 'Handoff'.` under **both** `algc` and `algvm` |
| `nm -gU` on either processor | `alg_carrier_blocking`, `_enter`, `_leave`, `_park` and the three interlocked — and **no `alg_carrier_call`** |

So the **running** half of level 3 is unreleased rather than merely the built-in:
at 0.7.7 a carrier can register, park, declare blocking and do interlocked
arithmetic, and cannot be handed work at all. ⚠️ **"In the language as of now"
means in the core's working tree**, and this repository cannot build the
compiler — `algc` is a tool on `PATH` and is treated as one. That is the rule
that already makes this file a record of what was *agreed* rather than a
citation, applied to a primitive instead of to a document: **a name read from a
working tree is not a name this library can call.** Nothing on the agreed
surface can be written against it until a formula ships it, and writing it
untested is the one thing `CLAUDE.md` forbids outright.

⚠️ **This is NOT the compiled-only objection a second time.** That one was about
what a green could be read to mean. This one is that there is nothing to run at
all: the primitive answers `Undefined variable` on both instruments here, so
there is no green and no red to read, and a unit written against it would be
neither tested nor testable.

### ⚠️ THE TREE WALKER'S REFUSAL IS A DECISION NOW, AND THE SUITE HAS NO SHAPE FOR IT

Settled by the core on 2026-12-14, by decision rather than by omission: the tree
walker keeps one environment per `Interpreter`, `Interpreter.a24`'s own test
blocks construct an Interpreter **inside** a running one — so a module-level
per-carrier copy would have the inner constructor clobber the outer's and break
the compiler's own suite — and making it per-instance *and* per-carrier is about
eighty-five sites across `LookupVariable` and the visitors, in the processor
everything else is measured against. Judged not worth it, and that judgement is
not argued with here: it is their cost and their instrument.

What it leaves is `algc --test` parking a handle and refusing to **run** work,
by name: `A carrier can run only compiled work; compile the program.`

⚠️ **The cost lands on the suite, and the suite has no shape for it.**
`algc --test` is `./test.sh`'s first pass and the default everywhere else, and
**a test cannot ask which processor it is on** — `ParamStr (0)` answers the
`.a24` source path under the interpreter and the machine alike, which is already
recorded. So a test that hands a carrier work under the tree walker **fails**
with that refusal; it does not skip. Three shapes are available and all three
are bad:

| | |
| --- | --- |
| let it fail under `algc` | `./test.sh`'s default pass goes red for something that is not a fault, which is how a suite stops being read |
| `try` the call and pass on either the work *or* the named refusal | a green that cannot fail — the rule this repository has paid for twice |
| keep carrier-running tests out of the unit's suite entirely | there is no compiled-only and no machine-only test path here, which is the compiled-only objection again |

⚠️ **So the ask is a PREDICATE, asked BEFORE the call rather than a code read
after it.** Something a test can put the question to — whether a carrier on this
processor can be handed work — so that the test branches and **says it skipped**.
That is exactly what `graph`'s `ALGOL24_LIB` test does, and why
`--test graph.a24` answers 431 whether or not the variable is set: a skip that
is visible is a measurement, where a pass on either branch is not.

⚠️ **A third status code out of `alg_carrier_call` is NOT a substitute, and it
is the tempting answer** — it is cheaper for the core and needs no new name. It
is read **after** the call, and a test that has already made the call has no
honest verdict left to give: it cannot separate "this processor declined" from
"the work did not run", which is the thing it was asserting. The code is still
worth having, so the shim is total over what it is told; it is simply not the
thing the test needs.

### ⚠️ THE LEAVE-SIDE DEADLOCK IN `alg_carrier_blocking` IS A FLOOR FOR THE CONCURRENT HALF

Reported by the core on 2026-12-14 and present from the day the primitive was
written. **Leaving** a span decrements `world_blocking` and then waits, without
counting itself as parked while it waits — so a collector already waiting on
`parked + blocking` waits for a thread that is itself waiting for that
collector. Named on both sides in one `thread backtrace all`. Fixed there with
two gate checks, each seen red for its own cause and green for the other's: one
slow read for the declaration side, many short reads against a looping collector
for the unwind. A span is left on every way out, a raise included — `AlgFrame`
records the depth and `alg_raise` unwinds to it, as it already does for the root
and hold stacks — so a `file_error` out of a wrapped read no longer leaves the
world stopped.

⚠️ **The thirteen declarations in five shims sit on exactly that primitive, and
the fix is NOT in 0.7.7.** What makes it latent here rather than live is the
same thing the core named: this library has one carrier and never starts a
second, so there is no concurrent collector to wait on — which is also the
ground on which the commit that put the declarations in claimed inertness.
⚠️ **That stops being true at the first line of the concurrent half**, which is
the whole of level 3. So the release carrying the leave-side fix is a **floor**
for anything this library runs on a second carrier rather than a courtesy, and
the thirteen wrappers go from inert to load-bearing and hazardous on the same
day. What made it live on the core's side is the runtime declaring its own
blocking I/O — eleven spans, `fopen` through the console and the error stream,
with four left undeclared deliberately — where before it the only declarations
anywhere were these thirteen.

⚠️ **There is no nesting question for the thirteen**, which is worth saying so
it is not re-derived: every one of them is pure C between the enter and the
leave, with no call back into the runtime, so none can find itself inside one of
the eleven. `world_blocking` is a count in any case.

⚠️ **AND THE AUTHOR OF THE RULE WAS CAUGHT BY IT**, which is the part to keep:
the core's own probe joined a thread in `stop_collector` without declaring
blocking, and the deadlock moved straight into their shim. The mandatory wrapper
is mandatory for its author too — and that is the argument for the probe helper
being one shape copied per file rather than a rule each of thirteen sites
remembers.

### v0.8.0 is installed, the concurrent half runs, and three details of the contract are not what was briefed

Measured 2026-12-14 against the installed 0.8.0 kegs, both processors and
compiled. ⚠️ **0.7.7 is gone from the Cellar**, so every 0.7.7 figure above is
now unconfirmable either way — the shelf-life rule, applied to this file's own
measurements rather than to a formula's contents.

**What was asked for is in, and it answers.** `alg_carrier_runnable (handle)`
is the predicate, read before the call:

| | `Handoff` | `runnable` on a fresh handle | `alg_carrier_call` |
| --- | --- | --- | --- |
| `algc` | `1`, `2`, distinct | **0** | raises `A carrier can run only compiled work; compile the program.` |
| `algvm` | `1`, `2`, distinct | **1** | `0`, and the work ran |
| compiled | `1`, `2`, distinct | **1** | `0`, and the work ran |

⚠️ **AND A REAL SECOND CARRIER RUNS GUEST WORK, WHICH IS THE WHOLE POINT OF
LEVEL 3 AND IS NOW MEASURED RATHER THAN PROMISED.** A scratch shim creates a
`pthread`, the thread calls `alg_carrier_enter` and gets slot **1**, calls
`alg_carrier_call` on a handle parked by main, and leaves — reaching all three
waypoints — while main waits in a declared blocking span on `pthread_join`. The
work assigned a guest global and built a String, and main read **both** back
afterwards. Under `algvm`. The same program under `algc` dies on the named
refusal, as designed.

⚠️ **AND THE PARKING HALF NEEDS NO `-DALG_CARRIERS` AT ALL.** Compiled twice
from one source: without the switch, `Handoff` answers a handle, `runnable`
answers **1**, and `alg_carrier_call` **runs the work** — on the calling thread,
which is the only carrier there is. Only `alg_carrier_enter` needs the switch,
and it raises when it is missing. So the asymmetry `CLAUDE.md` already records
for `alg_carrier_blocking` extends further than expected: three of the five
names are safe in any build, and the shim's conditional problem shrinks to the
one call that starts a thread.

### ⚠️ A RAISE OUT OF HANDED-OFF WORK DOES NOT ANSWER `2` — IT UNWINDS THROUGH THE C FRAME

The briefed contract is "`0` returned, `2` raised". ⚠️ **`2` was never
observed, and the reason is that there is nothing left to observe it with.**
Measured with counters either side of the call in the shim, work that does
`raise 'boom'`:

| | |
| --- | --- |
| entered the C wrapper | **1** |
| left the C wrapper | **0** |
| status the wrapper recorded | the sentinel, untouched |
| where the value arrived | the guest `try` **around the foreign call**, as `boom`; a raised instance arrives with its `ClassName` intact |

So the raise is an ordinary guest raise that passes straight **through** the
foreign frame. The status code is correct about returning and unreachable about
raising.

⚠️ **THAT IS A HANG WAITING FOR THE OBVIOUS CARRIER LOOP, AND IT ARRIVES BY A
DIFFERENT DOOR FROM THE ONE THIS FILE HAS BEEN WATCHING.** A carrier body
written the natural way —

```
which = alg_carrier_enter ();
alg_carrier_call (handle);
alg_carrier_leave (which);
```

— **loses its `leave`** whenever the work raises. The carrier stays on the
roster, and the next collection waits on a thread that will never answer: no
diagnostic, no exit code, no partial output, which is this file's own
description of the blocking hang. The core's assurance that a blocking span is
left on every way out, a raise included, is about `AlgFrame` and the blocking
depth — **registration is a different stack** and nothing measured here says it
unwinds.

⚠️ **The defence is entirely this library's and needs nothing from the core**,
which is worth saying before it reads as a blocker: `Handoff` parks *what it is
given*, so what gets parked is not a consumer's body but a wrapper of this
library's whose whole content is a `try` around it. A raise then never reaches
the boundary, the status code never has to carry one, and the carrier's `leave`
is reached because nothing unwinds past it. **Park a catcher, not a body** is
the rule, and it belongs in the loop rather than in a doc comment.

### ⚠️ A HANDLE IS SINGLE-USE, THERE IS NO DISCARD, AND `runnable` CONFLATES TWO ZEROES

Three properties measured together, none of them briefed, all of them the
queue's business:

| | |
| --- | --- |
| before the call | `runnable` **1** |
| after the call | `runnable` **0** |
| calling again | raises `That handle names no handed-off work.` |

So the park table releases an entry when it runs, which is right — a handle
cannot be run twice and cannot be double-queued. ⚠️ **But there is no
`alg_carrier_discard`**, checked by symbol on both 0.8.0 binaries, so a handle
parked and never called is a **permanent entry in a collector root**. That is
every handle on the tree walker, where nothing can ever run one — a test that
parks in order to ask `runnable` and then skips has leaked by construction.
Small, bounded by how many a program parks, and not nothing.

⚠️ **AND THE TWO ZEROES ARE NOT THE SAME ZERO.** `runnable` answers 0 for
*spent* and 0 for *this processor refuses*, and a caller cannot tell them apart.
For the skip test that is harmless, because the question is asked on a fresh
handle and 0 can only mean the processor. **For a dispatcher it is not**: a
queue that consults `runnable` before handing work out would read a refusing
processor as an empty queue and drop the work silently, reporting success — the
shape this library has twice been fooled by. So the queue must decide
whether carrier work is possible **once, at start-up, on a handle it owns**, and
never re-derive it per item.

### What was built on 0.8.0, and what level 3 still owes

The carrier layer, 2026-12-14. **No new public surface** — level 3 is the
surface §3 already agreed, running on carriers, so every name here is
`private`. Five functions in `threadsffi.c` over `Handoff` and
`alg_carrier_call`, and a class in the unit:

| | |
| --- | --- |
| `CarrierCanRun (Handle)` | the predicate, asked **before** the work is handed over |
| `CarrierStart (Handle)` | answers as soon as the thread exists, knowing nothing about the work |
| `CarrierDone (Slot)` | polls and **never waits**, so a verb here can still give way |
| `CarrierJoin (Slot)` | the one call that blocks, and so the one that declares a span |
| `CarrierWhich (Slot)` | which of the runtime's carriers it ran on |
| `Parcel` | the catcher that is parked instead of a consumer's body |

⚠️ **`Done` exists because this unit's model is that nothing blocks.** A
carrier that could only be joined would stop every thread the moment anything
waited on one — the fault `graph.Delay` already has against this unit, acquired
deliberately a second time. A poll is what lets `RunThreads` keep giving way.

⚠️ **And `CarriersRunWork` settles its verdict by RUNNING rather than by
asking.** It hands a body that does nothing to a real carrier and reads back
whether it ran, so the answer is a measurement. It is taken once and kept —
not for speed, but because a handle parked where nothing can ever run it cannot
be given back, so asking twice on the tree walker would leave two parked
entries rather than one. Where the answer is yes nothing is left behind at all,
the probe's own handle being spent by the carrier that ran it.

**Seen red before being believed**, each control for its own cause and each red
read rather than counted:

| perturbation | `algc` | `algvm` |
| --- | --- | --- |
| `CarrierWhich` forced to `0` | 41 of 41 pass | **1 of 41** — the right test, `Expected true but got 'false'` |
| the `try` taken out of `Parcel.Run` | **1 of 41** — `out of the work` escapes | **1 of 41**, same test, same message |
| a joined slot never freed | 41 of 41 pass | **1 of 41** — `Expected '2' but got '3'` |

⚠️ **THE FIRST ROW IS THE ONE THAT WAS WORTH THE TROUBLE, AND IT ANSWERS A
QUESTION THE COUNT CANNOT.** The suite reads **41 of 41 on both processors**
whether the machine ran the work on a carrier or took the refusal branch, which
is this file's own unreadable green exactly. `algc` staying green while `algvm`
goes red on that assertion is what proves the two branches are the two branches.

⚠️ **A fourth control failed for the wrong reason first**, and it is recorded
because it is L-11's shape found here rather than read about: the catcher
perturbation came back `Uncaught: Expect expression!` on both processors, which
is a **syntax error** — the marker had been written `/* … */`, and Algol-24 has
no block comment. A red for the wrong cause reads exactly like a red for the
right one. Re-run with `//` before any of it counted.

⚠️ **The carrier tests do NOT skip under the tree walker.** Each branches on
`CarriersRunWork ()` and the refusing branch asserts the **refusal** —
`CarrierCanRun` answers 0 and the parcel never ran — rather than asserting
nothing. A skip is a green that cannot fail; an asserted refusal can be seen
red, and row one above is where it was.

**What level 3 still owes**, none of it started:

| | |
| --- | --- |
| the queue | a shared runnable queue over park, unpark and interlocked compare-exchange. §2 settled that it is this library's **because** it can be written in Algol-24 |
| the interlocked cell | still not a Pointer this library hands out, per the section above; the shape is not decided |
| wiring | `Spawn`, `RunThreads` and `Thread` actually reaching a carrier, and `Synchronize`/`Queue` meaning what §3 says they become |
| migration | refusable per thread, which §7 already requires and nothing yet implements |

⚠️ **The queue is where `carrier var`'s nil-initializer hazard lands**, and it
is worth writing down before it is met: an initializer runs on whichever
carrier loaded the unit, so every other carrier's copy is `nil` until something
assigns it. The core lost an afternoon to `carrier var Live := True;` reading
as `nil`, hence falsey, hence a loop that ran no iterations and **reported
success**. A carrier given work of its own needs its state built on that
carrier before the work starts.

### ⚠️ 0.8.1 and 0.8.2, and the fault this library put in its own suite

**0.8.1 verified here on the instrument that found the problem.** The same
counters either side of `alg_carrier_call`:

| | entered C | left C | status |
| --- | --- | --- | --- |
| `algvm`, the work raises | 1 | **1** | **2** |
| `algc`, the processor refuses | 1 | **0** | the sentinel |

So the work's own raise is closed — the cause was a handler reading
`on E : Any`, which matches nothing [VAL-005] where a bare `on` is the
catch-all [STM-019] — and ⚠️ **the processor's refusal was still a raise
through the foreign frame at 0.8.1**, on the processor a first attempt is most
likely to point a loop at. Reported, and the core closed it in **0.8.2** by
answering **3**. `alg_handoff_discard` also verified: `before 1, after 0`.

⚠️ **AND A HANDLE-FREE PREDICATE WAS DECLINED FOR A GOOD REASON.** Asked for
`alg_carrier_carries_work ()` on the ground that *the refusal itself unwinds
through C, so the only safe way to ask is without calling.* That ground went
away with 0.8.2: calling is safe, so park-a-`DoNothing`-and-branch-on-3 asks the
same question with no new name. The core added that a *truly* handle-free
predicate is not implementable without new language surface — the runtime cannot
tell the tree walker from a compiled program, **both being compiled programs** —
so it would have to be a built-in to answer what `call` now answers for free.
Accepted.

### ⚠️ STARTING A CARRIER SUCCEEDS IN A BUILD THAT HAS NONE, AND THAT IS THIS LIBRARY'S OWN FAULT

The sharpest thing found today, and it was found by compiling the suite rather
than by reasoning. `CLAUDE.md` already carried the rule — **a shim is built once
and cannot know whether its consumer wanted carriers** — recorded for
`alg_carrier_blocking`, which is a silent no-op without the switch. It was never
applied to `alg_carrier_enter`, which **raises**.

⚠️ **The trap is that `CarrierStart` SUCCEEDS there.** Creating the thread is
all it does; the thread raises afterwards. So the raise reaches the calling
execution while that execution is somewhere else entirely, and a guest `try`
around the start *appears* to catch it.

| | |
| --- | --- |
| `threads`' suite, compiled **without** the switch | **faults** partway — `Uncaught: The program faulted.`, exit 70, four tests in |
| the same suite at the commit **before** this layer | **34 of 34**, exit 0, in the same configuration |
| a minimal program that catches the same raise, then allocates 50,000 times | survives, exit 0 |

⚠️ **THE CONTROL IS WHAT MAKES IT OURS RATHER THAN THE LANGUAGE'S**, and it is
also why reducing the case does not find it: the small program survives. Only
the suite, which keeps running afterwards, shows it. The mechanism — a longjmp
from the created thread onto the calling thread's stack — is **inference** and
is written here as such; what is measured is the three rows above.

**The fix needed nothing from the core.** A shim entry that registers the
**calling** thread and leaves again raises on the thread that caused it, which
is the ordinary shape of a foreign call that fails, so no thread is ever created
in a build that has none. `CarriersRunWork` asks that first and exits early.

⚠️ **And the probe does not disturb the main execution's own registration,
tested with an instrument whose red was already measured.** It answers main's
existing slot — **0** interpreted, on the machine and compiled alike — and
200,000 allocations afterwards collect and finish in **0.19 s**, where the
lost-leave control at the same count hangs until it is killed at 60 s. A probe
that had taken main off the roster would have hung exactly there.

**After the gate: 41 of 41 in four configurations** — interpreted, on the
machine, compiled with carriers, and compiled without. The last of those was
broken by this layer and is now claimed for the first time.

### ⚠️ "CANNOT USE A CARRIER" IS TWO UNRELATED REFUSALS, AND THE FIRST TESTS CONFLATED THEM

| | `alg_carrier_runnable` | a thread can register |
| --- | --- | --- |
| the tree walker | **0** — declines handed work | yes |
| compiled without the switch | **1** — runs it on the calling carrier | **no** |
| the machine, compiled with the switch | 1 | yes |

The refusing branch of each carrier test asserted `CarrierCanRun` answers 0,
which is true of the first row and **false of the second** — so those tests
failed in the compiled no-switch build for a reason that was not the fault under
test. ⚠️ **That is the same error as reading a red without reading what it
said**, one layer up: the assertion was about the wrong refusal.

So the unit records **why** — `this build has no carriers`,
`processor refuses handed work`, `a carrier could not be started`,
`carriers run work` — and each refusing branch asserts that the recorded reason
agrees with what the predicate answers independently. That is a check and not a
tautology: a verdict that set the wrong reason fails it.

### The carrier pool, and the first blocking declaration here that is load-bearing

Built 2026-12-14 on 0.8.1, still entirely `private`. Six more functions in
`threadsffi.c` over a 256-handle ring behind a mutex and a condition variable:
`pool_start`, `pool_submit`, `pool_ran`, `pool_queued`, `pool_stop`,
`pool_which`.

⚠️ **The pool is what `CarrierStart` is not.** A carrier per piece of work costs
a thread per task, and for the background work level 3 exists to serve — many
small jobs — that is most of the cost. Here the carriers start once and the work
is what moves.

⚠️ **ONLY INTEGERS CROSS, AND THAT IS NOW A MEASURED REQUIREMENT RATHER THAN A
PREFERENCE.** §2 settled that the queue is this library's *because* a queue over
the primitives can be written in Algol-24. It cannot be written as a shared
guest structure: a `List` or a variable mutated from two carriers has no defined
meaning, and the measurement below is what proved it. So the **hand-over** is C
holding handles, and the **policy** above it is Algol-24 against state each
thread owns — which is the same division, arrived at by the same rule, with the
seam moved to where the evidence put it.

⚠️ **AND THE WAIT IS WHERE `alg_carrier_blocking` STOPS BEING INERT.** A pool
carrier asleep on a condition variable is **registered and idle** — precisely
the case the declaration exists for, since a collection started elsewhere waits
on `parked + blocking` and a sleeping carrier reaches no safe point. The
thirteen declarations in the shims were claimed as doing nothing, correctly,
because this library had one carrier that never collects. This one does
something.

| the pool's wait | |
| --- | --- |
| declared | **0.83 s**, exit 0, the work's total exact, four carriers stopped |
| undeclared | **killed at 100 s**, stdout empty |

⚠️ **AND THE SUITE-LEVEL VERSION OF THAT CONTROL PROVED NOTHING**, which is the
part to keep. Removing the declaration and running the whole unit gives **47 of
47 both ways**: the pool tests allocate about 2,400 times and the collection
threshold is 100,000, so no collection ever happens while a worker waits. The
discriminating control needed **one job allocating 300,000 times** with three
workers idle beside it. Same rule as the lost-leave measurement two sections
up — **the pair has to separate before the numbers mean anything** — and a
suite-sized workload sits below the threshold at which it can.

### ⚠️ A READ-MODIFY-WRITE ON A GUEST GLOBAL LOSES UPDATES ACROSS CARRIERS

Found by writing a test that depended on it, which is the only reason it was
seen at all. Twelve pool jobs, each adding a fixed total into one module
variable:

| | |
| --- | --- |
| work the pool reported finished | **12** |
| parcels reporting `Ran` | **12**, all of them |
| the sum | **16412**, which is exactly **11 × 1492** |

So one increment of twelve was lost. A read, an add and a write are three steps
and nothing here makes them one. ⚠️ **One observation settles this, and that is
not this file's usual rule** — it is an *existence* claim about a race, where a
**liveness** claim needs repetition, which is why §5c's scheduler bug took
thirty-three runs to show and this took one.

Two things follow. The pool's queue holds Integers in C, as above. And each pool
job now writes **only what it owns**, with the aggregate taken on the calling
carrier after the work is known to be finished.

⚠️ **The same failure carried a second cause and the wrong one was more
obvious.** The assertion also used a hand-computed constant — `1692`, where the
real total is `1492` — so the first red had two faults in it at once. The test
now **derives** the expected figure from one job and asserts the rest match,
which cannot be wrong by arithmetic. Written down here because the lesson is
general: a figure a test asserts should be derived where it can be, and a red
with two causes is read wrongly by default.

### ⚠️ [FUN-017] BIT A THIRD TIME TODAY, SELF-INFLICTED, IN THE SCRATCHPAD

The compiled suite reported **6 of 47 failed** in both compiled configurations,
every one of them `No foreign symbol 'alg_libthreads_pool_start'`. The binary
was built into the scratchpad, which still held a `libthreadsffi.so` copied
there hours earlier for an unrelated probe — and a bare library name is searched
**beside the running binary first**. Removing the stale copy: **47 of 47, both
compiled builds, exit 0.**

Twice before in the same session: `algvm` answering `No foreign symbol` for a
scratch program because it resolved its own **bundled** snapshot, and this.
⚠️ **So a scratch experiment needs the same discipline `test.sh` has** — the
processor copied beside the shims, and nothing stale anywhere the search can
reach. The rule this file already states for the suite is not a rule about the
suite.

**Four configurations, 47 of 47 each**: interpreted, on the machine, compiled
with carriers, compiled without.

### 0.8.2 closes the last instance of the shape, and does not move this library's floor

Verified 2026-12-15 on the installed 0.8.2 kegs, through the same counters that
found the original fault:

| | entered C | left C | status |
| --- | --- | --- | --- |
| `algc`, the processor refuses | 1 | **1** | **3** |
| `algvm`, the work raises | 1 | **1** | **2** |

So `enter` then `call` then `leave` keeps its `leave` on **both** processors now:
neither a raise out of handed-off work nor a processor's refusal unwinds through
the foreign frame any more. `3` rather than a negative or a reuse of `2` because
a caller testing the answer for truth reads any non-zero as "raised", which is
survivable, where a negative reads as *runnable* to a caller testing `!= 0` —
this library's own `alg_libthreads_carrier_can_run` being the case that decided
it.

⚠️ **THE FLOOR STAYS 0.8.1 AND THE REASON IS WORTH STATING, SINCE A NEWER
RELEASE IS THE TEMPTING ANSWER.** What this library needs is the **leave-side
deadlock fix**, which is 0.8.1; 0.8.2's status is a diagnostic improvement for
code that calls on a processor which refuses, and nothing here does — the
verdict gates on `CarrierHere` and `CarrierCanRun` before any call, and the pool
is never started where carriers cannot run work. Predicted before the upgrade
and the suite was unmoved by it: **52 of 52 on both processors**.

## Appendix: how this was gathered

Line references were read from this repository on 2026-12-12 and the static
counts came from `grep -c '^static ' *ffi.c`. [RT-012], [MOD-013], [MOD-017]
and [FUN-014] were read from the specification. The behavior of `clock ()` in
seconds is asserted by existing tests in `crt.a24` and `sound.a24` rather than
taken from the rule alone.

⚠️ **No compiler source was read**, and the core's two documents were read as
reference material in the same way the specification is. The SDL constraints —
rendering on the creating thread, Cocoa's main thread — are SDL's documented
requirements and are **not** measured here; nothing in this repository has run
a second carrier.
