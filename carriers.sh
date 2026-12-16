#!/bin/sh
# The four configurations `threads` is claimed on, as one command.
#
# ⚠️ This claim has been made by hand several times and nothing re-checked it,
# which is how a count in CLAUDE.md goes stale -- the same shelf-life rule this
# repository already carries for what a formula ships. The interpreter and the
# machine are covered by `./test.sh` and `ALGOL24_PROCESSOR=algvm ./test.sh`;
# what has only ever been done by hand is the two COMPILED builds, with and
# without the carrier switch, and those are what this script exists for.
#
# ⚠️ BOTH compiled builds matter and the second is the one that bites. A shim is
# built once and cannot know whether its consumer wanted carriers, so a program
# compiled WITHOUT `-DALG_CARRIERS` must still work -- that configuration was
# broken by this library twice in one day, once by an asynchronous raise and
# once by a hand-written 32-bit signature read as 64.
#
# ALGOL24_PROCESSOR picks the compiler, including an absolute path to a staged
# build. TSAN=1 builds both under ThreadSanitizer instead, which is the only
# instrument that has ever found a carrier race here: the suite passed 58 of 58
# in the same run as the race that `DEFECTS.md` L-15 records.
set -e

cd "$(dirname "$0")"

PROCESSOR=${ALGOL24_PROCESSOR:-algc}
PROCESSOR_PATH=$(command -v "$PROCESSOR" || echo "$PROCESSOR")

# Homebrew installs a shell wrapper; follow it to the real executable, the same
# way test.sh does and for the same reason.
case "$(head -1 "$PROCESSOR_PATH" 2>/dev/null)" in
    '#!'*)
        TARGET=$(sed -n 's/.*exec[[:space:]]*"\([^"]*\)".*/\1/p' "$PROCESSOR_PATH" | head -1)
        [ -n "$TARGET" ] && [ -x "$TARGET" ] && PROCESSOR_PATH=$TARGET
        ;;
esac

[ -x "$PROCESSOR_PATH" ] || { echo "carriers.sh: no '$PROCESSOR'" >&2; exit 1; }

UNIT=${1:-threads.a24}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

./build.sh > /dev/null

# ⚠️ algol.c and algol.h come from wherever --compile puts them, which is
# beside the processor that emitted them. Taking all of a build's files from one
# place is what keeps a staged build honest; mixing two is this library's
# characteristic error.
"$PROCESSOR_PATH" --compile --test --out="$WORK" "$UNIT" 2>/dev/null

cp ./*ffi.so "$WORK"/ 2>/dev/null || true

CC=${CC:-cc}
FLAGS="-std=c11 -O2"
if [ -n "$TSAN" ]; then
    FLAGS="-std=c11 -O1 -g -fsanitize=thread"
    $CC $FLAGS -dynamiclib -o "$WORK/libthreadsffi.so" threadsffi.c
fi

$CC $FLAGS -DALG_FFI -DALG_CARRIERS -o "$WORK/with"    "$WORK"/*.c -lffi -lm -lpthread
$CC $FLAGS -DALG_FFI                -o "$WORK/without" "$WORK"/*.c -lffi -lm

FAILED=0
for BUILD in with without; do
    OUT=$("$WORK/$BUILD" 2>&1) || true
    LINE=$(printf '%s\n' "$OUT" | sed 's/\x1b\[[0-9;]*m//g' \
           | grep -oE 'All [0-9]+ tests passed|[0-9]+ of [0-9]+ tests failed|faulted' \
           | head -1)
    RACES=$(printf '%s\n' "$OUT" | grep -c 'WARNING: ThreadSanitizer' || true)

    case "$BUILD" in
        with)    LABEL="compiled, carriers on " ;;
        without) LABEL="compiled, carriers off" ;;
    esac

    if [ -n "$TSAN" ]; then
        echo "  $LABEL: ${LINE:-no verdict}, $RACES races"
        [ "$RACES" = "0" ] || FAILED=1
    else
        echo "  $LABEL: ${LINE:-no verdict}"
    fi

    case "$LINE" in
        'All '*) ;;
        *) FAILED=1 ;;
    esac
done

# ⚠️ A deadlock cannot be a test block: what stops is the program running the
# tests. So it is a program of its own with a limit on it. 30,000 jobs hung 6
# runs of 6 on library v0.5.2, where 1,000 hung none; a sound run takes about 8 s.
# Not under TSan, which is too slow for a limit to mean anything.
if [ -z "$TSAN" ] && [ "$UNIT" = "threads.a24" ]; then
    mkdir "$WORK/idle"
    "$PROCESSOR_PATH" --compile --out="$WORK/idle" testdata/idle.a24
    cp ./*ffi.so "$WORK/idle"/
    $CC $FLAGS -DALG_FFI -DALG_CARRIERS -o "$WORK/idle/idle" "$WORK/idle"/*.c -lffi -lm -lpthread
    OUT=$(cd "$WORK/idle" && perl -e 'alarm shift; exec @ARGV' "${IDLE_SECONDS:-60}" ./idle 30000 2>&1) || true

    if [ "$OUT" = "30000 jobs" ]; then
        echo "  idle carriers and collections: ended"
    else
        echo "  idle carriers and collections: DID NOT END: $OUT"
        FAILED=1
    fi
fi

[ "$FAILED" = "0" ] || { echo "carriers.sh: a compiled configuration is not green" >&2; exit 1; }
echo "carriers.sh: $UNIT green compiled both ways${TSAN:+, no races}"
