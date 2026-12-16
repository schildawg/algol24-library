# Report: a `CriticalSection` does not keep two carriers apart

From `prism`, 2026-12-15, on library 0.5.0 and Algol-24 0.8.5. The fault is in
`threads.a24`. `REPORT-CARRIERS.patch`, beside this file, is a tested fix. It
applies to `main` at `4b34a83` and needs no change to the core or the shim.

## What happens

Four carriers each add 20,000 to one total inside one section:

```algol24
uses threads;

// Four carriers add to one total inside one CriticalSection. Right is 80000.
var Guard := CriticalSection ();
var Total := 0;
var Refused := 0;

procedure Adder ();
begin
    for var I := 0; I < 20000; I := I + 1 do
    begin
        Guard.Enter ();
        try Total := Total + 1; finally Guard.Leave (); end
    end
end

WriteLn ('carriers: ' + Str (CarriersAvailable ()));
var Jobs := [];
for var N := 0; N < 4; N := N + 1 do Jobs.Add (Offload (Adder));
for var J in Jobs do
begin
    if not J.WaitFor (20000) then WriteLn ('still waiting after 20 s');
    if J.Failure () <> nil then WriteLn ('raised: ' + Str (J.Failure ()));
end
WriteLn ('total ' + Str (Total) + ' of 80000');
Halt (0);
```

Expected 80,000. Four runs gave between 20,016 and 20,046, and three of the four
bodies ended in a raise, either `this execution does not hold the section.` or
`the section is held and this execution cannot give way.`

It also fails without any race in timing. Here the main program holds the
section throughout:

```algol24
uses threads;

var Guard := CriticalSection ();
var Took := nil;

procedure Other (); begin Took := Guard.TryEnter (); end

if not CarriersAvailable () then WriteLn ('no carriers here');
Guard.Enter ();
Offload (Other).WaitFor (5000);
WriteLn ('main holds it; a carrier''s TryEnter answered ' + Str (Took));
```

It should answer `false`. It answered `true` in three runs of three, and did the
same where a `Thread` held the section instead of the main program.

## Why

1. **A carrier can pass for the holder.** The holder is recorded as `Active`,
   an ordinary variable. An offloaded body therefore reads whatever the main
   carrier is running at that moment, `nil` or a `Thread`, which is exactly what
   the section recorded. `Mine ()` then answers true.
2. **Taking it is not atomic.** `TryEnter` tests `Held` and then sets it, so two
   carriers can both find the section free.
3. **`Enter` raises where it should wait.** An offloaded body has nothing to
   yield to, so `Yield ()` answers False and `Enter` raises. `Offload`'s
   documentation says the waiting paths of `Sleep`, `CriticalSection` and `Gate`
   nap there instead. `CriticalSection.Enter` has no such path.

The first cause reaches further than sections. `OnThread ()` also reads
`Active`, so `Sleep` in an offloaded body can believe it is on a `Thread`, set
that thread's `WakeAt`, and spin rather than nap. That is from reading the code;
I did not measure it.

## The fix

- `Active` becomes `private carrier var`. It is `nil` on every carrier but the
  main one, which also corrects `OnThread ()`.
- The holder is the carrier's slot together with `Active`.
- The section's fields are read and written under a latch, one interlocked cell
  shared by all sections. `Offload` makes it just before starting the pool, so a
  program that never offloads pays nothing for it.
- `Enter` naps for a millisecond and tries again when the holder is on another
  carrier. It still raises when the holder is on its own carrier, since nothing
  could release the section then.

**Costs and choices to weigh:**

- The latch keeps one of the 256 cells, so 255 jobs can be outstanding rather
  than 256. `Offload`'s message and documentation still say 256.
- A cell for each section would contend less, but nothing gives it back when the
  section is dropped.
- `Offload`'s paragraph on sections ("it is the sharing that is unwise") needs
  rewriting, and the patch leaves it alone.
- The two programs above would make good tests. The patch does not add them.

## How it was checked

- The first program gives 80,000 and the second `false`, every time, on the
  released 0.8.5 `algvm` and on one with the core's fixes.
- `threads.a24`'s suite: 58 of 58 on `algc`, on `algvm`, and compiled with and
  without carriers.
- `TSAN=1 ./carriers.sh`: 0 races both ways.
- The first program, cut to 1,000 additions each, on a ThreadSanitizer build of
  the machine: 0 races in three runs. An earlier draft read the holder outside
  the latch in `Enter`, and the sanitizer caught it.

`TSAN=1 ./carriers.sh` also reports 0 races without the fix, since no test
shares a section between carriers.

## Why prism wants it

The mesher should run on carriers, reading edits and plots that the main thread
writes. Until sections hold, each job has to take a copy.

The core has five defects of its own from the same review, in its
`REPORT-CARRIERS.md`. One of them crashes programs with more than 256 globals or
constants on several carriers, and this patch does not change that.
