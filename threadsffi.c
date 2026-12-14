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

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

/* Declaring a blocking call to the carrier roster, when there is one.
 *
 * A thread entering a call that reaches no safe point must say so, or a
 * collection started from another carrier waits on it forever. Measured: the
 * hang has no diagnostic, no exit code and no partial output, the line printed
 * before the call dying buffered -- so adding prints to find where it stopped
 * produces nothing at all. The main execution is on the roster as well, so a
 * nap on the main thread is in scope for the rule exactly as a carrier's is.
 *
 * The primitive is PROBED rather than declared, which keeps this unit's
 * compiler floor where it is. An undefined `alg_carrier_blocking` would stop
 * the shim loading against every release older than the primitive, and the
 * rule here is that a floor is worth paying for a consumer-visible benefit and
 * not otherwise. Absent, declaring blocking is a no-op, which is the right
 * answer rather than a fallback: a processor without carriers has no roster to
 * wait on. It also means this file needs no `-undefined dynamic_lookup`, and
 * so cannot acquire that flag's mid-run `missing symbol called`.
 *
 * `dlsym` is never undefined in practice however it is linked, because the
 * thing that loaded this file did so with `dlopen`.
 *
 * ONE variable carries the whole handshake, and it is never left NULL once
 * resolved: a thread reads either NULL, and probes again harmlessly, or a
 * pointer it can call. A second flag would need ordering between two writes,
 * and a reader seeing the flag before the pointer would skip the declaration
 * and hang -- which is the one failure this code exists to prevent.
 */
static void alg_blocking_absent (int entering)
{
    (void) entering;
}

static void (*alg_blocking_fn) (int) = NULL;

static void alg_blocking (int entering)
{
    void (*fn) (int) = alg_blocking_fn;

    if (fn == NULL)
    {
#ifdef _WIN32
        *(void **) (&fn) = (void *) GetProcAddress (GetModuleHandleA (NULL),
                                                    "alg_carrier_blocking");
#else
        *(void **) (&fn) = dlsym (RTLD_DEFAULT, "alg_carrier_blocking");
#endif
        if (fn == NULL)
        {
            fn = alg_blocking_absent;
        }

        alg_blocking_fn = fn;
    }

    fn (entering);
}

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
    alg_blocking (1);
    Sleep ((DWORD) millis);
    alg_blocking (0);
#else
    {
        struct timespec want;

        want.tv_sec  = (time_t) (millis / 1000);
        want.tv_nsec = (long) ((millis % 1000) * 1000000L);

        alg_blocking (1);
        nanosleep (&want, NULL);
        alg_blocking (0);
    }
#endif

    return millis;
}
