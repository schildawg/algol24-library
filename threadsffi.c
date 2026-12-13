/* Foreign code for `threads`: one primitive, and deliberately only one.
 *
 * The unit is pure Algol-24 apart from this function. A sleep is the single
 * thing on its surface the language genuinely cannot express -- a wait written
 * in Algol-24 is a spin on `clock ()`, which burns a core for the duration and
 * is a different thing that merely has the same effect on a wall clock.
 *
 * `crtffi.c` carries a nap already, and this is a second copy rather than a
 * dependency on purpose: `uses crt` would make a threading unit drag in a
 * terminal, which is the argument that already keeps `Delay` out of `sound`.
 *
 * POSIX declarations need a feature-test macro and macOS needs a second one,
 * or `nanosleep` is hidden under -std=c11 by glibc and musl. Both lines come
 * before every include. `crtffi.c` is the model.
 */

#define _XOPEN_SOURCE 700
#define _DARWIN_C_SOURCE

#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

/* Sleeps for `millis`, answering the milliseconds it actually asked the host
 * for. Total by construction: a negative count sleeps not at all and answers
 * zero, and an absurd one is clamped to a day so that a wrong caller cannot
 * hang a test suite. The answer exists so a test can assert a known value
 * rather than merely that the call returned.
 */
int64_t alg_libthreads_nap (int64_t millis)
{
    if (millis <= 0)
    {
        return 0;
    }

    if (millis > 86400000)
    {
        millis = 86400000;
    }

#ifdef _WIN32
    Sleep ((DWORD) millis);
#else
    {
        struct timespec want;

        want.tv_sec  = (time_t) (millis / 1000);
        want.tv_nsec = (long) ((millis % 1000) * 1000000L);

        nanosleep (&want, NULL);
    }
#endif

    return millis;
}
