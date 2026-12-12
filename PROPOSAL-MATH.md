# Proposal: the rest of `math`'s trigonometry, rounding and ranges

**Status:** **ON HOLD as of 2026-12-11**, at the user's direction, while the
way an ask is made from here is reviewed. Nothing in the review below is
withdrawn and no code was written against it. Written 2026-12-11 out of the
`prism` port (schildawg's voxel engine, over SDL 3 and OpenGL ES), which has
written each of these for itself.

**Reviewed 2026-12-11 by the library project on 0.5.7.** Every factual claim
below was checked and holds. **Ten of the eleven functions are recommended**,
one with a different name; the typed `Min`/`Max` overloads are **not**, and the
need behind them has been sent to the core instead as
`PROPOSAL-TYPE-PARAMETERS.md`. The findings follow. The ask itself is left
unedited.

---

## What the review found

### Recommended as proposed

**The five foreign functions** — `Tan`, `ArcSin`, `ArcCos`, `ArcTan2`,
`Power` — are gaps on exactly the footing of `Sin`, `Cos`, `ArcTan`, `Exp` and
`Ln`, with no new machinery and nothing to decide.

⚠️ **The `Power` argument is the strongest thing in this document and it is
right.** Measured: `Exp (3.0 * Ln (-2.0))` is **NaN** where `pow (-2, 3)` is
**-8**. So `prism`'s hand-written `Power` is wrong for every negative base, and
the library's would close a live fault in a real consumer rather than merely
save it some lines.

`ArcSin` and `ArcCos` answering NaN rather than clamping is already
precedented here — `Sqrt (-1.0)` answers NaN. `ArcTan2 (Y, X)` keeping Y first
is not lineage-following: every implementation does, and reversing it would be
a trap. `ArcTan2 (0.0, -1.0)` was confirmed exactly π, so the Annex F carve-out
from `AssertNear` is real.

**`Floor` and `Ceil`**, and the premise under them was checked rather than
taken: `Trunc (1.0E300)` really does answer the exact 301-digit Integer. So
"unbounded, on `Trunc`'s precedent" is a fact, and answering `Integer` rather
than `Double` is consistent with the standing rule against inheriting Pascal's
bounds.

**`DegToRad` and `RadToDeg`**, keeping the proposed `D * Pi / 180.0` grouping,
which avoids a pre-rounded constant. ⚠️ **But not for the reason given.**
"Named as Free Pascal names them" is not sufficient here — `CLAUDE.md` holds
that *"Turbo Pascal did it this way" is never on its own a reason*, and Free
Pascal is further from the homage than Turbo Pascal is. Re-derived: these names
are worth keeping because **they say which direction they go**, where
`prism`'s own `Radians (D)` does not say what `D` is.

### Recommended with a different name

⚠️ **`EnsureRange` should be `Clamp`.** The same rule applies and this time it
changes the answer. `EnsureRange` reads as a procedure that asserts something
rather than a function that answers a value — and the measured demand is
literally for the other name, since **`prism` wrote `Clamp`**, 21 calls. Taking
a consumer's own good name and replacing it with a worse one, on a lineage this
project has already declined to treat as authoritative, is the one naming
choice here that is backwards. Keep the raise on `Low > High`: Free Pascal
leaving it unspecified is a limitation, not a model.

### Not recommended: the typed `Min` and `Max` overloads

The problem is real and the mechanism works as described — measured on 0.5.7, a
named call binds, answers a typed result and warns nothing. What the document
does not price is the positional call.

| measured on 0.5.7 | result |
| --- | --- |
| three overloads, positional call | `[WARN] 'Min' selects among 3 overloads at run time.` |
| positional `Min`/`Max` call sites **in the library** | **32** — 21 in units, 1 in examples, **10 in `REFERENCE.md`** |

So every one of those 32 begins warning, and so does every consumer's. Three
things make that worse than it reads:

- **`REFERENCE.md` is the worst-hit file.** It exists to model correct usage,
  and every `Min`/`Max` example in it would emit a warning.
- **The gate cannot see it.** Warnings went to stderr in 0.3.2, so
  `check-reference.py` still passes — the same invisible-breakage shape that
  has had to be corrected twice in this repository already.
- **Existing calls go dynamic.** "Selects among 3 overloads at run time" means
  code that resolved statically now pays a run-time selection.

⚠️ **And it fails the standard the specification sets for itself.** §18.4 says
this of the `and`/`or`/`not` warning, having counted what it would fire on
across 1,774 tests in three codebases before writing it:

> So the warning arrives on new code rather than on anything already written,
> which is what makes it **a scalpel rather than a migration**.

That sentence describes a different warning and is cited here as a principle,
not as a rule about this one — but it is the test that document applies when
judging a warning acceptable, and typed overloads fail it.

⚠️ **The remedy is also at the wrong level, which is the more useful finding.**
With the single untyped `Min` the library ships, **nothing warns** — the only
failure is `Expected Double, found an untyped expression.` The blocker is
**assignability**, not overload selection, and the overloads are a workaround
that provokes a warning which was behaving correctly all along. `PROPOSAL-TYPE-PARAMETERS.md`
asks the core for the thing that removes the reason to want them:
`function Min (A : T, B : T) : T`, one signature, which fixes all four of this
library's untyped routines and deletes `prism`'s 101 casts without rewriting a
call or adopting named arguments at every one.

If that ask is declined, the library-side answer that costs existing code
nothing is **distinct names** — a typed `MinOf`/`MaxOf` pair — rather than
overloads beside the untyped ones.

### One claim not reproduced

⚠️ **P-23 did not reproduce on 0.5.7.** The reported divergence — `algvm`
omitting the warning for a positional `Max (X, Y)` with both arguments declared
`Double` — does not happen here: the interpreter, the bytecode machine and
compiled C each warn once, on that exact shape and on a mixed one. Either it is
fixed or it needs a narrower reproduction than the obvious reading gives. Worth
rechecking before that entry stands.

### The scope decisions are well judged

Declining `SmoothStep` as GLSL's, and `Sign`, `Hypot`, `Log10` and `Log2` for
want of measured demand, is the discipline this project uses everywhere. So is
declining an exact-Integer `Power` on the ground that nothing asks for it yet —
the same reasoning that parked the global-object discovery write-up in
November.

---

## The original ask follows, unedited

This recommends **eleven functions** for `math`, each one a routine `prism`
already carries a hand-written copy of, named as Free Pascal's `Math` unit names
them; and **typed overloads of `Min` and `Max`**, chosen at a call by naming
their parameters. Which of them to build is the user's to name; this is the
case for each.

---

## The demand, measured

Counted in `prism/engine/*.a24`:

| what `prism` wrote | calls | what it stands in for |
| --- | --- | --- |
| `Radians (Degrees)` | 54 | `DegToRad` |
| `FloorOf (V) : Integer` | 47 | `Floor` |
| `Clamp (V, Low, High)` | 21 | `EnsureRange` |
| `SmoothStep (Low, High, X)` | 12 | — kept in `prism`; a shader's word, not a library's |
| `Bearing (Y, X)` — `atan2`, quadrant by quadrant | 11 | `ArcTan2` |
| `HalfAngle (C)` — arccosine through `ArcTan` | 4 | `ArcCos` |
| `Power (X, P)` — as `Exp (P * Ln (X))` | 3 | `Power` |
| `Max (…) as Double`, `Min (…) as Double` | **101 casts** | typed `Min` and `Max`, chosen by name, see below |

Two of the hand-written ones are subtly wrong in ways the library's would not
be: `Power` through `Exp` and `Ln` answers NaN for any negative base, `(-2)³`
included, and `HalfAngle` clamps its argument, hiding a cosine that drifted past
one instead of answering NaN as `Sqrt` and `Ln` do for theirs.

---

## The functions

**Foreign, because they are libm's and the language cannot compute them better**
— the same footing as `Sin`, `Cos`, `ArcTan`, `Exp` and `Ln`:

| function | C | notes |
| --- | --- | --- |
| `Tan (X : Double) : Double` | `tan` | |
| `ArcSin (X : Double) : Double` | `asin` | NaN outside −1 … 1, libm's answer, as `Sqrt` answers NaN for a negative |
| `ArcCos (X : Double) : Double` | `acos` | the same |
| `ArcTan2 (Y : Double, X : Double) : Double` | `atan2` | Y first, as C and Free Pascal both have it; −π … π |
| `Power (X : Double, P : Double) : Double` | `pow` | a negative base to an integral power is defined: `Power (-2.0, 3.0)` is `-8.0` |

Tests for these use `AssertNear`, as the library's house style requires for
anything libm need not round correctly, except where C99's Annex F pins an exact
answer (`ArcTan2 (0.0, -1.0)` is π, `Power (X, 0.0)` is `1.0`).

**In Algol-24, because the language can say them:**

| function | answer |
| --- | --- |
| `Floor (X : Double) : Integer` | the greatest Integer not above X |
| `Ceil (X : Double) : Integer` | the least Integer not below X |
| `DegToRad (D : Double) : Double` | `D * Pi / 180.0` |
| `RadToDeg (R : Double) : Double` | `R * 180.0 / Pi` |
| `EnsureRange (V : Double, Low : Double, High : Double) : Double` | V brought within Low … High |

**`Floor` and `Ceil` answer an Integer, on `Trunc`'s precedent.** `Trunc` answers
the exact Integer for any finite Double, `Trunc (1.0E300)` included, and refuses
only NaN and the infinities; `Floor` and `Ceil` are `Trunc` and a step of one
where the fraction says so, and refuse what `Trunc` refuses with its own
messages, `Floor of NaN.` and so on. A Double-answering floor is `Int` adjusted,
which the library already has the half of. Free Pascal's `Floor` answers an
Integer too, bounded to 64 bits; this one is not bounded, which is the library's
standing rule about Pascal's limits.

**`EnsureRange` is Free Pascal's name** for what C++ calls `clamp`. Low above
High raises `EnsureRange: Low is above High.`, where Free Pascal's answer is
unspecified.

---

## Typed `Min` and `Max`, chosen by naming their parameters

`Min` and `Max` are untyped by design — *"in that operand's own type"* — so their
result is an untyped expression, which a `Double` variable, field or parameter
refuses (`Expected Double, found an untyped expression.`). Hence `prism`'s 101
casts.

**Overloads beside the untyped pair, their parameters named apart**, in the
library's own names for each kind — `X` for a Double, as `Sqrt (X)`; `N` for an
Integer, as `Odd (N)`:

```algol24
function Min (A, B);                                  // as today: either operand's own type
function Min (X : Double, Y : Double) : Double;
function Min (M : Integer, N : Integer) : Integer;
```

with `Max` the same. **A call names the one it means**, and binds to it before
the program runs:

```algol24
var Speed : Double := Min (X: Wanted, Y: Limit);
var Count : Integer := Max (M: Seen, N: 1);
```

That is the remedy §18.4 of the specification gives for this exact case: where
several overloads take the count written, a positional call *"still warns,
because from there only the argument types could tell them apart and no static
rule may read those"*, and *"it is not raised where a named argument decides the
call"*. Measured on Algol-24 0.5.7, both processors: named calls bind, answer
typed results with no cast, and warn nothing. A positional call still reaches
the untyped pair's behavior, and warns, which is the warning doing its job.

**It is better than the cast it replaces**, not only shorter to read. `Max (A,
B) as Double` asserts a type and fails at run time if wrong; `Max (X: A, Y: B)`
is checked where it is written, the arguments against `Double` as well as the
result.

One divergence turned up in testing it: `algvm` leaves out the specified warning
on `Max (X, Y)` with both arguments declared `Double`, positionally, where the
compiled build gives it. It is a report for the language, `prism`'s DEFECTS.md
P-23, and does not affect the named calls.

## Not proposed

- **An exact Integer `Power`** — `2` to the `100` as the 31-digit Integer, as
  `Power (M: 2, N: 100)` beside the Double one. It fits the library's rule about
  unbounded Integers, but nothing measured asks for it.
- **`SmoothStep`**, which is GLSL's and belongs where it is.
- **`Sign`, `Hypot`, `Log10`, `Log2`** — Free Pascal has them, and `prism` has
  not needed them.
