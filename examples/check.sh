#!/bin/sh
#
# The example must produce the same output three ways: interpreted, as a
# self-contained binary, and as a binary beside its shims.
#
# This is the only check in the repository that exercises the whole story --
# that the library's units compile into an application, that the C shims reach
# it under either linking, and that a compiled program agrees with the
# interpreter. Everything else here tests one unit at a time.
#
# It is also why the example seeds the generator instead of randomizing: three
# runs of a program that chose its own seed could not be compared at all.
#
# ⚠️ AND IT IS WHY `offload` IS CHECKED HERE RATHER THAN ONLY TESTED. The tree
# walker refuses carrier work by name and runs the body on the calling
# execution; a compiled build carries -DALG_CARRIERS and really hands it to
# another core. Measured: the same probe answers `carriers: false` interpreted
# and `carriers: true` compiled. So requiring the three runs to print the same
# bytes is not a formality -- it is the whole of what `Offload` promises, which
# is that a program is correct whether or not a carrier took the work.
#
# The example therefore prints nothing that varies by machine: not how many
# carriers ran, not which ran what, not the order they finished.

set -eu

test -f examples/statistics.a24 || {
    echo 'examples/check.sh: run me from the repository root' >&2
    exit 2
}

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# ⚠️ THE INTERPRETED RUN GOES THROUGH A COPY OF THE PROCESSOR PLACED BESIDE THE
# LOCAL SHIMS, for DEFECTS.md H-5's reason -- [FUN-017] searches a bare library
# name beside the running binary first, so a bare `algc` resolves the INSTALLED
# shim and never reaches the one build.sh just wrote. This script ran a bare
# `algc` until 2026-12-15 and nothing showed it, because every symbol the
# statistics example needs had already shipped. The carrier example is the first
# here to call one that had not: it answered
# `No foreign symbol 'alg_libthreads_cell_new'`.
#
# Third harness in this repository to carry this fault -- test.sh, then
# check-reference.py, then this -- which makes it the house's characteristic
# mistake rather than three accidents.
PROCESSOR_PATH=$(command -v algc)
case "$(head -1 "$PROCESSOR_PATH")" in
    '#!'*)
        TARGET=$(sed -n 's/.*exec[[:space:]]*"\([^"]*\)".*/\1/p' "$PROCESSOR_PATH" | head -1)
        [ -n "$TARGET" ] && [ -x "$TARGET" ] && PROCESSOR_PATH=$TARGET
        ;;
esac
ALGC=./.check-algc
cp "$PROCESSOR_PATH" "$ALGC"
trap 'rm -rf "$WORK" "$ALGC"' EXIT

"$ALGC" examples/statistics.a24 > "$WORK/interpreted.txt"

examples/build.sh --static > /dev/null
cp examples/build/statistics "$WORK/standalone"
( cd "$WORK" && ./standalone ) > "$WORK/static.txt"

examples/build.sh > /dev/null
( cd examples/build && ./statistics ) > "$WORK/dynamic.txt"

FAILED=0

if ! diff -q "$WORK/interpreted.txt" "$WORK/static.txt" > /dev/null; then
    echo 'example: the self-contained binary disagrees with the interpreter'
    diff "$WORK/interpreted.txt" "$WORK/static.txt" || true
    FAILED=1
fi

if ! diff -q "$WORK/interpreted.txt" "$WORK/dynamic.txt" > /dev/null; then
    echo 'example: the dynamically-linked binary disagrees with the interpreter'
    diff "$WORK/interpreted.txt" "$WORK/dynamic.txt" || true
    FAILED=1
fi

# The same three ways for the carrier example.
EXAMPLE=offload examples/build.sh --static > /dev/null
cp examples/build/offload "$WORK/offload-standalone"
( cd "$WORK" && ./offload-standalone ) > "$WORK/off-static.txt"

EXAMPLE=offload examples/build.sh > /dev/null
( cd examples/build && ./offload ) > "$WORK/off-dynamic.txt"

"$ALGC" examples/offload.a24 > "$WORK/off-interpreted.txt"

for WAY in static dynamic; do
    if ! diff -q "$WORK/off-interpreted.txt" "$WORK/off-$WAY.txt" > /dev/null; then
        echo "offload: the $WAY binary disagrees with the interpreter"
        echo "  which means work on a carrier and work on the calling execution"
        echo "  did not answer the same thing, the one promise Offload makes"
        diff "$WORK/off-interpreted.txt" "$WORK/off-$WAY.txt" || true
        FAILED=1
    fi
done

if [ "$FAILED" = 0 ]; then
    echo "example: $(wc -l < "$WORK/interpreted.txt" | tr -d ' ') lines, identical interpreted and both ways compiled"
    echo "offload: $(wc -l < "$WORK/off-interpreted.txt" | tr -d ' ') lines, a carrier and the caller agree"
fi

exit "$FAILED"
