# Proposal: a way to say a subprogram answers what it was given

**From:** the `algol24-library` project, as a user of the language

**Status:** **UNANSWERED, and live.** ⚠️ **This block recorded an answer
that has since been withdrawn.** It read: *"ANSWERED SMALLER, and not
refused"*, citing the core's `PROPOSAL-UNTYPED-ASSIGNMENT.md` — which proposed
that [VAL-001]'s five assignment contexts be made to agree, a parameter and a
return already accepting an untyped expression where a declaration, an
assignment and a field refuse it, so that all five accept with the guard the
parameter context already carries and the 101 casts go.

Checked 2026-12-11, that file is **not in the compiler repository, tracked or
untracked**; it was never committed, and the work behind it was stopped as
running against the specification — which is the core's account of it, not a
measurement taken here. So **the ask below stands open**, and
nothing has been built here on the strength of the answer. ⚠️ **A reply read
from a working tree is not a decision.** This block asserted one as fact, and
`CLAUDE.md` repeated it.

⚠️ **What survives is what was MEASURED here, not what was replied.** Three
things came out of that review and were verified in this repository on 0.5.7,
so they hold whoever said them — and two of them are errors in this document
rather than open questions:

- **Open question 1 had the conservative direction backwards.** It offered
  refusing a mismatched unification as "defensible and the conservative start".
  Measured, `Min (2.5, 7)` answers `2.5`, `Min ('b', 'a')` answers `a` and
  `Max (3, 1.5)` answers `3` — all working programs today. Refusing would have
  broken them, against this document's own promise that nothing already written
  changes meaning. `T` must degrade to `Any`, never refuse.
- **Open question 2's cheap answer costs half the benefit.** `Abs` is
  `Exit 0 - X` and `Sqr` is `Exit X * X` — arithmetic on `T`, which a strict
  check against an unconstrained type variable must refuse. So "check the body"
  would retype two of the four routines this document exists to retype, and
  "do not check it" is what the other two require.
- **The spelling risk has an answer this document did not find:**
  `function Min of T (A : T, B : T) : T`, using the `of` the type syntax
  already has. No new token, and `T` is unmistakable from a class of that name.

⚠️ **And reviewing this document turned up a defect in the language** —
`DEFECTS.md` **L-7**, a declared return type enforced by nothing. Confirmed
here on all three processors: a function declaring `: Integer` answers a
String, `var N : Integer` holds it, and `N is Integer` is false. That is the
sharper form of what this document was circling: it worried that a type
variable would "manufacture a promise nothing checks", and a written return
type already is one.

The ask follows unedited.

**Concerns:** one type variable on a subprogram, substituted at the call. No
constraints, no bounds, no variance, no inference through a body. A declaration
device, not a type system.

---

## Summary

Four routines in `math` — `Abs`, `Sqr`, `Min`, `Max` — take their result type
from their argument. The language has no way to say that, so they are written
**untyped**, and an untyped expression is not assignable to a written type:

```console
var D : Double := Min (A, B);
Expected Double, found an untyped expression.
```

Every caller that wants the value in a typed variable writes a cast. `prism`
has written **101** of them.

What is asked for is the spelling:

```algol24
function Min (A : T, B : T) : T;
```

`T` is bound at the call from the arguments, and the call's result type is
whatever it bound to. One function, one signature. Nothing else changes.

---

## The demand, measured

| | |
| --- | --- |
| casts in `prism/engine/*.a24` to get a typed `Min`/`Max` | **101** |
| routines in `math` untyped for this reason alone | **4** — `Abs`, `Sqr`, `Min`, `Max` |
| positional `Min`/`Max` call sites in this library | **32** — 21 in units, 1 in examples, 10 in `REFERENCE.md` |

That third row is the cost of the obvious library-side workaround, and is why
this document exists. `PROPOSAL-MATH.md` proposed typed overloads beside the
untyped pair, distinguished by naming their parameters at the call. It works —
measured on 0.5.7, a named call binds, answers a typed result and warns
nothing. But a **positional** call then has three signatures of its arity:

```console
[WARN] over.a24:25: 'Min' selects among 3 overloads at run time.
```

So all 32 sites here begin warning, and so does every consumer's. ⚠️ **By the
standard the specification sets for itself, that is the wrong shape.** §18.4
says this of the `and`/`or`/`not` warning, having instrumented a compiler to
count what it would fire on across 1,774 tests in three codebases before
writing it:

> So the warning arrives on new code rather than on anything already written,
> which is what makes it **a scalpel rather than a migration**.

⚠️ **That sentence is about a different warning and is quoted as a principle
rather than as a rule about this one.** But it is the standard that document
applies to itself when deciding a warning is acceptable, and typed overloads
fail it: they fire on code already written, here and downstream. This proposal
asks for the thing that makes them unnecessary.

---

## The blocker is assignability, not overload selection

Worth establishing, because it decides where the fix belongs. With the
**single** untyped `Min` the library ships today, nothing warns at all — the
only failure is the assignment:

| what was run | what happened |
| --- | --- |
| one untyped `Min`, positional call | **no warning**; `Expected Double, found an untyped expression.` |
| two typed overloads + untyped, positional | warns, `selects among 3 overloads at run time` |
| two typed overloads, **no** untyped, arguments declared `Double` | **still warns**, and the typed result does assign |
| two overloads of **differing arity** | **no warning** — binds statically |

So the warning is working exactly as specified throughout. It is not the
obstacle; it is what the workaround provokes. The obstacle is one sentence:
an untyped expression cannot meet a written type.

---

## Why this is not the rule the specification already refused

⚠️ **This proposal does NOT ask for argument types to decide overload
selection.** That is refused, and the reason is good:

> **It is not raised where the argument COUNT decides the call.** Arity is not
> a type and settles nothing about a value, which is exactly why it can be read
> early … Where several signatures take the count written, every one of them
> still warns, because from there only the argument *types* could tell them
> apart and no static rule may read those.

In a gradual system a declared type is a promise rather than a fact, so letting
selection read one would make the same call text reach different code depending
on how much annotation happens to be present nearby. Adding an annotation would
silently change behavior. That is a sound refusal and this document does not
reopen it.

**A type parameter is a different thing, and the difference is the whole
argument:**

| | reads argument types to… | can change which code runs |
| --- | --- | --- |
| type-based overload selection (refused) | choose **among signatures** | **yes** — a different body |
| a type parameter (this ask) | fill in **one signature's** result type | **no** — there is one body |

With one signature there is nothing to select. Arity alone still decides the
call, exactly as specified. `T` affects only what the *expression's type* is
afterwards, and the body compiled is the same body in every case.

⚠️ **And it degrades to today's behavior rather than to a surprise.** Where an
argument's type is not known — `Any`, or an unannotated `var` — `T` binds to
`Any` and the result is untyped, which is precisely what `Min` answers now. So
an annotation added or removed changes the result *type* and never the
semantics. The fragility that killed type-based selection does not arise.

---

## The smallest form that solves it

⚠️ **It can be a call-site device only.** The body already compiles: `Min` is
untyped today and its body is checked as untyped code. Nothing about that needs
to change. What is asked for is:

1. a type variable may appear where a parameter's type and the result type are
   written;
2. at a call, it is bound by matching the written parameter types against the
   argument types;
3. the call's result type is what it bound to.

No constraints, no bounds, no variance, no inference through the body, no
checking of the body against `T` as an opaque type. If the body is compiled
exactly as the untyped version is compiled now, this is **propagating a result
type at a call** rather than a type system.

**The notation is half-built already.** `List of T` and `Map of T` are in the
type syntax [VAR-008], and a final `List of T` parameter already gathers
[FUN-005]. What is missing is a type variable on a *subprogram*. Measured on
0.5.7, writing one today parses and then fails at the call, `T` being taken for
a concrete type nobody declared:

```console
$ algc tp.a24
No matching signature for Min.
```

---

## What does not change

- **No existing program changes meaning.** There is one signature where there
  was one signature; arity still decides; a call with untyped arguments answers
  what it answers today.
- **No new warning on anything already written.** This is the whole point
  against the overload route: the 32 call sites in this library and every
  consumer's keep working and become *statically* typed rather than untyped.
- **Overload selection is untouched**, and so is the rule that no static rule
  may read argument types in order to choose between signatures.
- **A program that uses none of this pays nothing**, the substitution being at
  compile time.

---

## Risks

**It is the thin end of generics, and that should be said rather than
glossed.** Every language that added one type variable was then asked for
bounds, for variance, for type classes. The honest answer is that this asks for
substitution and nothing else, and that a later bound or constraint would be a
separate decision made on its own evidence — not that the pressure will not
come.

**A type variable is a name, and names collide.** `T` is a plausible class
name. The syntax has to say what is a type variable and what is a type in
scope, or a program with a class called `T` changes meaning. Naming the
variables in the declaration — some marker at the subprogram — avoids guessing.

**It makes a result type depend on an argument's declared type**, which is new
even though it cannot change which body runs. A reader has to look at the call
to know what an expression's type is. That is true of every generic function in
every language and is the price of the feature.

---

## Open questions

Each of these is the core's to decide; this library has no standing to.

1. **What unifies.** `Min (2.5, 7)` asks `T` to be both `Double` and
   `Integer`. Either refuse the call, or widen per [VAL-001], which the
   language already has a rule for and which is the natural answer. Refusing is
   defensible and would be the conservative start.
2. **Is the body checked against `T`?** The cheapest answer is no — compile it
   as untyped code, as today. A stricter answer catches more and costs a
   checker.
3. **Syntax, and how a type variable is distinguished** from a class of that
   name. See the risk above.
4. **Does it apply to methods, constructors and `extension` subprograms**, or
   to free subprograms only? `math` needs only the last.
5. **How it reads against `List of T`'s existing `T`** [FUN-005, VAR-008] —
   whether that is the same device generalised or a separate spelling that
   happens to share a letter.

---

## What this library would do with it

- **Retype `Abs`, `Sqr`, `Min` and `Max`** from untyped to type-preserving,
  which removes a documented standing cost to every caller: `CLAUDE.md` has
  carried *"a type-preserving routine must be written untyped, and that costs
  the caller something"* since those four were written.
- **Answer `PROPOSAL-MATH.md`'s `Min`/`Max` ask** without typed overloads, so
  `prism` deletes 101 casts without rewriting a call and without adopting named
  arguments at every one.
- **Stop needing the cast in `REFERENCE.md`'s own examples**, where ten
  positional `Min`/`Max` calls currently stand as the recommended usage.

Nothing here is a new unit's worth of surface. It is four signatures changing in
one file.

---

## Appendix: how the evidence was gathered

Every figure came from running `algc` and `algvm` **0.5.7** on macOS/arm64, or
from counting call sites with `grep`. The specification was read at commit
`5953d56` (2026-12-08).

⚠️ **The two quotations are from different warnings and are not
interchangeable.** The arity passage — *"Arity is not a type and settles
nothing about a value"* — belongs to the overload-selection warning, which
§18.4 calls the first of six, and is a rule about this subject. The *"scalpel
rather than a migration"* sentence belongs to the `and`/`or`/`not` truthiness
warning and is quoted as a design principle the document applies to itself. A
first draft of this proposal ran them together as though both were about
overloads; they are not.

The programs: three overloads of `Min` — untyped, `Double`, `Integer` — called
both positionally and with named arguments, under the interpreter, the bytecode
machine and compiled C, with stdout and stderr separated; the same two typed
overloads with the untyped one removed; two overloads of differing arity; a
single untyped `Min` with its result assigned to a `Double`; and a subprogram
written with a `T` parameter. Call sites were counted across `./*.a24`,
`examples/*.a24` and `REFERENCE.md`.

⚠️ **No compiler source was read.** This library's rules forbid reading the
implementation to work out how something behaves; the specification is
reference material and the behavior above was established by running programs
written for the purpose.
