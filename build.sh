#!/bin/sh
#
# The library's own C, as a shared library the units reach through
# `external '...' in '...'`.
#
# A unit's foreign declaration names the file by its platform spelling, so the
# extension below and the one written in the .a24 sources have to agree.

set -eu

CC=${CC:-cc}
CFLAGS=${CFLAGS:--std=c11 -O2 -Wall -Wextra}

# The shims are named .so on EVERY platform, macOS included, and the units'
# declarations say .so throughout.
#
# `dlopen` reads a file's contents and not its extension -- measured: a Mach-O
# built with -dynamiclib and named libprobeffi.so loads on macOS and its symbol
# resolves. So one spelling serves macOS, Linux and the BSDs, where a .dylib
# literal would have needed the sources rewritten per platform. A foreign
# declaration's `in` clause takes a string literal and cannot ask what host it
# is on, which is what made that rewrite the only alternative.
#
# Only the FLAG differs, the two toolchains spelling "build a shared library"
# differently. `file lib*.so` will say Mach-O here and ELF on Linux.
case "$(uname -s)" in
    Darwin) SHARED=-dynamiclib ;;
    *)      SHARED='-shared -fPIC' ;;
esac

# Most of the C here needs nothing but libc. soundffi.c is the exception: it
# reaches SDL2's audio device, so it needs SDL's headers to compile and its
# library to link. `sdl2-config` answers both and is what Homebrew's sdl2
# installs, so the path is not hardcoded here the way `graph`'s own
# declarations have to hardcode it -- a foreign declaration's `in` clause
# takes a string literal and a build script does not.
#
# SDL rather than CoreAudio since 0.1.5: CoreAudio is a macOS framework and
# exists nowhere else, so the unit it backed could only ever have made a noise
# on one operating system. SDL_INIT_AUDIO opens no window and needs no display
# server, so this costs a dependency and not a window system.
flags_for () {
    case "$1" in
        ./soundffi.c|./graphffi.c) sdl2-config --cflags --libs ;;
        *)                         echo "" ;;
    esac
}

# ⚠️ -lm SO A SHIM OWNS ITS OWN MATH RATHER THAN BORROWING THE HOST'S. A shared
# object is allowed an undefined symbol, which is resolved at dlopen time out of
# whatever the running program happens to have loaded -- so graphffi.c's arcs,
# where gcc folds a sin/cos pair into one `sincos` call, linked here with that
# symbol undefined and worked only because algc had libm. It does, since
# compiler 0.4.1, and that is a fact about the host and not about this file. A
# no-op on macOS, where math is part of libSystem.
# ⚠️ A STAMP, SO `./test.sh` CAN PROVE WHICH SHIM ANSWERED.
#
# [FUN-017] searches a bare library name beside the running binary, then an
# installed library, then the working directory -- and both formulae install a
# snapshot of this library's lib*ffi.so. So a processor on the PATH resolves the
# INSTALLED shim, and a gate built on it tests C it never compiled: measured,
# 78 of math's tests passed against a Round answering 999999. DEFECTS.md H-5.
#
# The hash of every shim source goes into libmathffi.so as ALG_BUILD_STAMP and
# into .build-stamp beside it. test.sh asks the resolved library for it and
# stops if the answer is not this one.
STAMP=$(cat ./*ffi.c | shasum | cut -c1-16)
printf '%s' "$STAMP" > .build-stamp

for SRC in ./*ffi.c; do
    NAME=$(basename "$SRC" .c)
    LINK=$(flags_for "$SRC")
    # shellcheck disable=SC2086
    $CC $CFLAGS $SHARED -DALG_BUILD_STAMP="\"$STAMP\"" \
        -o "lib$NAME.so" "$SRC" $LINK -lm
    echo "lib$NAME.so"
done

# The child dos's Exec test runs on Windows, where an argument travels as one
# command line and only a program that reports Windows' own split of it can
# say whether it survived. Built there and nowhere else: a POSIX Exec passes a
# real vector, and its test needs nothing but /bin/sh. See dosargs.c.
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*)
        # shellcheck disable=SC2086
        $CC $CFLAGS -o dosargs.exe dosargs.c -lshell32
        echo "dosargs.exe"
        ;;
esac
