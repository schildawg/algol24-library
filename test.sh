#!/bin/sh
#
# Every unit's test blocks.
#
# Unit tests are the whole of the testing story here. Conformance cases,
# refusals and interpreted-versus-compiled comparison belong to the compiler
# project; this is a library written by a user of the language, and it is tested
# the way any Algol-24 program is.

set -eu

# graph's tests open windows. Under SDL's dummy video driver they open them
# nowhere, so a test run does not flash windows across the desktop. Running a
# unit directly -- `algc --test graph.a24` -- uses the real driver, which is
# harmless and occasionally worth watching.
export SDL_VIDEODRIVER=dummy

# sound's tests compute every note and play none of them. Without this a test
# run would fill the room, which is the same bargain the line above strikes
# for graph's windows.
export ALG_SOUND=dummy

# graph reads its glyph files from the working directory, and from an installed
# library second -- named by this. Pointing it at the repository root is what
# lets the fallback be tested at all: a test writes a probe font here under a
# name the working directory does not hold, and resolving it proves the second
# place was tried. A run without it skips that one test rather than failing.
export ALGOL24_LIB="$PWD"

# A variable whose value is not ASCII, for dos to read back. Windows' narrow
# getenv decodes by the ANSI code page, so this is what showed GetEnv answering
# something other than what was set there. A run without it skips that one
# test rather than failing, as with ALGOL24_LIB above.
export ALGOL24_TEST_TEXT='café ✓'

# The units reach the library's own C through a shared library, so a stale one
# would be tested instead of the source beside it.
./build.sh > /dev/null

# ⚠️ THE PROCESSOR IS RUN FROM A COPY PLACED HERE, AND THAT IS WHAT MAKES THIS
# GATE TEST THIS LIBRARY'S OWN C AT ALL.
#
# [FUN-017] searches a bare library name beside the RUNNING BINARY first, then
# an installed library, then the working directory. Both formulae now install a
# snapshot of this library's lib*ffi.so, so a processor on the PATH finds the
# installed shim and never reaches the one ./build.sh just wrote above.
#
# Measured: with libmathffi.so rebuilt so alg_libmath_round answers 999999,
# `algc --test math.a24` from the PATH reports all 78 tests passed, and the
# same run through a copy placed here reports 6 of 78 failed. The gate was
# silently green about code it had not executed. DEFECTS.md H-5.
#
# A copy is the whole fix, because "beside the running binary" then means this
# directory. It is the same binary byte for byte, so nothing about what is
# tested changes, and it needs no compiler build tree. ⚠️ A SYMLINK DOES NOT
# WORK -- it is resolved, so the search starts from the real location.
#
# Set ALGOL24_PROCESSOR to test another one: `ALGOL24_PROCESSOR=algvm ./test.sh`
# runs every unit on the bytecode machine instead.
PROCESSOR=${ALGOL24_PROCESSOR:-algc}
PROCESSOR_PATH=$(command -v "$PROCESSOR") || {
    echo "test.sh: no '$PROCESSOR' on the PATH" >&2
    exit 1
}

# ⚠️ AND THE THING ON THE PATH IS NOT THE BINARY. Homebrew installs a shell
# wrapper, so copying what `command -v` finds copies a script whose `exec`
# lands back in libexec -- where "beside the running binary" is the install,
# which is the very thing being avoided. The wrapper also sets ALGOL24_LIB to
# the install's lib, clobbering what this script exports. Follow it to the real
# executable.
case "$(head -1 "$PROCESSOR_PATH")" in
    '#!'*)
        TARGET=$(sed -n 's/.*exec[[:space:]]*"\([^"]*\)".*/\1/p' "$PROCESSOR_PATH" | head -1)
        [ -n "$TARGET" ] && [ -x "$TARGET" ] && PROCESSOR_PATH=$TARGET
        ;;
esac

# The copy is named after the processor's BASENAME, because ALGOL24_PROCESSOR
# may be an absolute path and not a name on the PATH -- which is how a
# prerelease is driven: the core stages built binaries in a directory and this
# script runs one of them beside the local shims, with nothing installed and no
# tap involved. A path was accepted here and then used verbatim in the copy's
# name, which failed as `././private/tmp/.../algc-under-test`.
UNDER_TEST=./.$(basename "$PROCESSOR")-under-test
cp "$PROCESSOR_PATH" "$UNDER_TEST"
# ⚠️ And assert the copy really did reach the local shims, so that this cannot
# go quietly back to testing the installed ones. build.sh stamps the current
# source into libmathffi.so; if what answers is not that stamp, the gate is
# lying and says so instead.
STAMP=$(cat .build-stamp)
PROBE=./.shim-stamp-probe.a24

cat > "$PROBE" <<'EOF'
/// Answers the stamp build.sh compiled into libmathffi.so.
///
/// Reached by a bare name, so it resolves wherever [FUN-017] sends it -- which
/// is the whole question this probe exists to settle.
/// A buffer crosses as a `Pointer`, which is this library's convention for
/// every shim that fills one -- `dos`'s `RawGetEnv` is the model.
function Stamp (Into : Pointer, Max : Integer) : Integer;
    external 'alg_libmath_build_stamp' in 'libmathffi.so';

// Ask the length, then size the buffer exactly: `Buffer.Text` refuses a buffer
// holding a zero byte, so a generous one would fail on its own trailing zeros.
var N := Stamp (nil, 0);
var B := Buffer (N);

Stamp (B.Address, N);

WriteLn (B.Text);
EOF

trap 'rm -f "$UNDER_TEST" "$PROBE"' EXIT INT TERM

SEEN=$("$UNDER_TEST" "$PROBE" 2>/dev/null | tail -1 || true)

if [ "$SEEN" != "$STAMP" ]; then
    echo "test.sh: the shims under test are not the ones build.sh wrote." >&2
    echo "  expected stamp: $STAMP" >&2
    echo "  got:            ${SEEN:-<nothing>}" >&2
    echo "  See DEFECTS.md H-5." >&2
    exit 1
fi

UNITS=${*:-$(ls ./*.a24)}
FAILED=0

for UNIT in $UNITS; do
    printf '%s: ' "$(basename "$UNIT" .a24)"

    if OUTPUT=$("$UNDER_TEST" --test "$UNIT" 2>&1); then
        echo "$(printf '%s\n' "$OUTPUT" | grep -c 'Test:') tests passed"
    else
        echo 'FAILED'
        printf '%s\n' "$OUTPUT"
        FAILED=1
    fi
done

if ! ./check-reference.py; then
    FAILED=1
fi

if ! examples/check.sh; then
    FAILED=1
fi

exit "$FAILED"
