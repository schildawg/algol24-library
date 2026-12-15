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

/* --------------------------------------------------- carriers, level 3 --- */

/* Starting an OS carrier, giving it one piece of handed-off work, and asking
 * whether it has finished.
 *
 * Three primitives rather than one, and the shape is the unit's model rather
 * than the host's: `Start` hands the work over and answers at once, `Done` is a
 * poll that never waits, and `Join` is the one call that blocks. A scheduler
 * here gives way instead of blocking, so a carrier it cannot poll would stop
 * every thread the moment it waited on one -- the same fault `graph.Delay`
 * already has against this unit.
 *
 * Work reaches a carrier as an opaque Integer from `Handoff`, which parks a
 * callable in a table the collector treats as a root. Nothing about a Value
 * crosses this boundary; an Integer does.
 *
 * `alg_carrier_call` is resolved by probe, like the blocking primitive above
 * and for a weaker version of the same reason: an undefined symbol would stop
 * this shim loading for every consumer of `threads`, including the ones using
 * nothing but `Sleep`.
 *
 * The slot answered by `alg_carrier_enter` is recorded so that a test can
 * assert the work ran somewhere other than the main execution. A green that
 * only shows the right answer cannot tell a real second carrier from the work
 * having quietly run on the caller.
 */

#ifndef _WIN32
#include <pthread.h>
#endif

#include <stdatomic.h>

#define ALG_CARRIERS_MAX 32

struct alg_carrier_slot
{
#ifdef _WIN32
    HANDLE           thread;
#else
    pthread_t        thread;
#endif
    atomic_int       state;      /* 0 free, 1 running, 2 finished, 3 joined */
    atomic_int       status;     /* what alg_carrier_call answered, or -99 */
    atomic_long      which;      /* the carrier slot the runtime gave it */
    int32_t          handle;
};

static struct alg_carrier_slot alg_carriers[ALG_CARRIERS_MAX];

static int32_t (*alg_call_fn)     (int32_t) = NULL;
static int32_t (*alg_runnable_fn) (int32_t) = NULL;
static int64_t (*alg_enter_fn)    (void)    = NULL;
static void    (*alg_leave_fn)    (int64_t) = NULL;

/* Looks one runtime name up, by the same route `alg_blocking` uses. */
static void *alg_runtime_symbol (const char *name)
{
#ifdef _WIN32
    return (void *) GetProcAddress (GetModuleHandleA (NULL), name);
#else
    return dlsym (RTLD_DEFAULT, name);
#endif
}

/* Resolves the four carrier names, answering whether all of them are there.
 *
 * All four or none: a build carrying some of them is a release this code has
 * no account of, and guessing which half is present is how a hang gets shipped.
 */
static int alg_carrier_resolve (void)
{
    if (alg_call_fn == NULL)
    {
        *(void **) (&alg_call_fn)     = alg_runtime_symbol ("alg_carrier_call");
        *(void **) (&alg_runnable_fn) = alg_runtime_symbol ("alg_carrier_runnable");
        *(void **) (&alg_enter_fn)    = alg_runtime_symbol ("alg_carrier_enter");
        *(void **) (&alg_leave_fn)    = alg_runtime_symbol ("alg_carrier_leave");
    }

    return alg_call_fn     != NULL && alg_runnable_fn != NULL
        && alg_enter_fn    != NULL && alg_leave_fn    != NULL;
}

/* What a carrier thread does: register, run the one piece of work, deregister.
 *
 * The work is parked as a CATCHER rather than as a consumer's body, which is
 * the unit's doing and not this file's. It matters here because a raise out of
 * handed-off work does not come back as a status: it unwinds through this
 * frame, taking the deregistration with it and leaving the carrier on the
 * roster for a collection that then waits on it forever. Measured. So the
 * status below is only ever `0`, and the guest is what keeps it that way.
 */
static void alg_carrier_body (struct alg_carrier_slot *slot)
{
    int64_t which = alg_enter_fn ();

    atomic_store (&slot->which, (long) which);
    atomic_store (&slot->status, (int) alg_call_fn (slot->handle));

    alg_leave_fn (which);

    atomic_store (&slot->state, 2);
}

#ifdef _WIN32
static DWORD WINAPI alg_carrier_trampoline (LPVOID arg)
{
    alg_carrier_body ((struct alg_carrier_slot *) arg);
    return 0;
}
#else
static void *alg_carrier_trampoline (void *arg)
{
    alg_carrier_body ((struct alg_carrier_slot *) arg);
    return NULL;
}
#endif

/* Registers the CALLING thread as a carrier and leaves again, answering the
 * slot it was given, or -1 where the runtime has no carrier primitives.
 *
 * This is the gate that has to come first, and the reason is a hazard this
 * library created for itself. `alg_carrier_enter` raises in a program compiled
 * without the carrier switch -- and `alg_libthreads_carrier_start` SUCCEEDS
 * there, because creating the thread is what it does and the thread raises
 * afterwards. So the raise arrives on the caller's execution while the caller
 * is somewhere else entirely, and a guest `try` around the start appears to
 * catch it while the unwind is really happening from another thread. Measured:
 * the unit's own suite, compiled without the switch, faults partway through,
 * where the same suite before this layer existed passed 34 of 34.
 *
 * Asked from the calling thread instead, the raise unwinds on the thread that
 * caused it, which is the ordinary foreign-call shape and is safe. In a build
 * that has carriers the main execution is already registered, so this answers
 * its existing slot -- measured as 0 on the interpreter, the machine and a
 * compiled program alike -- and leaving it does NOT take main off the roster:
 * 200,000 allocations afterwards collect and finish in 0.19s, where a genuinely
 * lost registration hangs until it is killed.
 */
int64_t alg_libthreads_carrier_here (void)
{
    int64_t which;

    if (!alg_carrier_resolve ())
    {
        return -1;
    }

    which = alg_enter_fn ();
    alg_leave_fn (which);

    return which;
}

/* Whether a carrier on this processor could run the work at this handle.
 *
 * Answers 1 for yes, 0 for no and -1 where the runtime has no such primitive.
 * The question is asked BEFORE the work is handed over, because the answer
 * after it has been is the same `0` whether the processor declined or the work
 * simply ran: the tree walker refuses carrier work by name, and a handle is
 * spent once it has been called.
 */
int64_t alg_libthreads_carrier_can_run (int64_t handle)
{
    if (!alg_carrier_resolve ())
    {
        return -1;
    }

    return alg_runnable_fn ((int32_t) handle) != 0 ? 1 : 0;
}

/* Hands the work at Handle to a new OS carrier and answers a slot, or
 * a negative reason: -1 no carrier primitives, -2 every slot taken, -3 the host
 * refused a thread.
 *
 * Answers as soon as the thread exists. Nothing is known about the work at that
 * point, which is the whole intent.
 */
int64_t alg_libthreads_carrier_start (int64_t handle)
{
    int i;

    if (!alg_carrier_resolve ())
    {
        return -1;
    }

    for (i = 0; i < ALG_CARRIERS_MAX; i += 1)
    {
        int expected = 0;

        if (atomic_compare_exchange_strong (&alg_carriers[i].state, &expected, 1))
        {
            break;
        }
    }

    if (i == ALG_CARRIERS_MAX)
    {
        return -2;
    }

    alg_carriers[i].handle = (int32_t) handle;
    atomic_store (&alg_carriers[i].status, -99);
    atomic_store (&alg_carriers[i].which, -1);

#ifdef _WIN32
    alg_carriers[i].thread = CreateThread (NULL, 0, alg_carrier_trampoline,
                                           &alg_carriers[i], 0, NULL);
    if (alg_carriers[i].thread == NULL)
    {
        atomic_store (&alg_carriers[i].state, 0);
        return -3;
    }
#else
    if (pthread_create (&alg_carriers[i].thread, NULL,
                        alg_carrier_trampoline, &alg_carriers[i]) != 0)
    {
        atomic_store (&alg_carriers[i].state, 0);
        return -3;
    }
#endif

    return (int64_t) i;
}

/* Whether the carrier at Slot has finished its work. Never waits.
 *
 * 1 finished, 0 still running, -1 for a slot that names no carrier. This is
 * what lets a waiting verb here give way rather than block, which is the whole
 * of the unit's model.
 */
int64_t alg_libthreads_carrier_done (int64_t slot)
{
    if (slot < 0 || slot >= ALG_CARRIERS_MAX)
    {
        return -1;
    }

    return atomic_load (&alg_carriers[slot].state) >= 2 ? 1 : 0;
}

/* Waits for the carrier at Slot, releases it and answers what the work
 * answered: 0 for returned, or -1 for a slot that names no carrier.
 *
 * This is the one call here that blocks, so it declares the span. A collection
 * started from another carrier would otherwise wait on this thread for as long
 * as the work takes, which for a background task is unbounded.
 */
int64_t alg_libthreads_carrier_join (int64_t slot)
{
    int64_t status;

    if (slot < 0 || slot >= ALG_CARRIERS_MAX)
    {
        return -1;
    }

    if (atomic_load (&alg_carriers[slot].state) == 0)
    {
        return -1;
    }

    alg_blocking (1);
#ifdef _WIN32
    WaitForSingleObject (alg_carriers[slot].thread, INFINITE);
    CloseHandle (alg_carriers[slot].thread);
#else
    pthread_join (alg_carriers[slot].thread, NULL);
#endif
    alg_blocking (0);

    status = (int64_t) atomic_load (&alg_carriers[slot].status);
    atomic_store (&alg_carriers[slot].state, 0);

    return status;
}

/* Which carrier of the runtime's the work at Slot ran on, or -1 if it has not
 * started yet.
 *
 * The main execution is carrier 0, so a figure above it is this library's
 * evidence that the work really left the calling thread. Without it a correct
 * answer cannot be told from the work having quietly run on the caller, which
 * is a green that cannot fail.
 */
int64_t alg_libthreads_carrier_which (int64_t slot)
{
    if (slot < 0 || slot >= ALG_CARRIERS_MAX)
    {
        return -1;
    }

    return (int64_t) atomic_load (&alg_carriers[slot].which);
}
