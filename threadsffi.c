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
#include <unistd.h>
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

/* The runtime's carrier primitives are THIRTY-TWO BIT and these declarations
 * said otherwise for a day.
 *
 * `alg_carrier_enter` answered only small positive slots while a build without
 * carriers RAISED, so a 64-bit declaration was indistinguishable from a correct
 * one -- the upper half being zero either way. When the raise became a `-2`
 * instead, the same declaration answered **4294967294**, which is `>= 0`, so
 * every guard here that asks whether registering succeeded said yes. Measured
 * three ways through one symbol: as `int32_t` **-2**, as `int` **-2**, as
 * `int64_t` **4294967294**. That is `CLAUDE.md`'s own H-1 exactly -- a
 * mismatched foreign signature is not an error, it is a plausible wrong number.
 *
 * AND THE WIDTHS WERE PUBLISHED ALL ALONG. `algol.h` -- the header this
 * library already copies to compile a program -- declares every one of them:
 * `int32_t alg_carrier_enter(void)`, `void alg_carrier_leave(int32_t)`,
 * `int32_t alg_carrier_call(int64_t)` and `int32_t alg_carrier_runnable(int64_t)`.
 * These four were hand-written from a description instead, which also had the
 * HANDLE narrowed to 32 bits in two of them -- latent only because a handle is
 * small today. A signature that exists in a header is not a thing to infer.
 */
static int32_t (*alg_call_fn)     (int64_t) = NULL;
static int32_t (*alg_runnable_fn) (int64_t) = NULL;
static int32_t (*alg_enter_fn)    (void)    = NULL;
static void    (*alg_leave_fn)    (int32_t) = NULL;
static int32_t (*alg_slot_fn)     (void)    = NULL;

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
        *(void **) (&alg_slot_fn)     = alg_runtime_symbol ("alg_carrier_slot");
    }

    return alg_call_fn     != NULL && alg_runnable_fn != NULL
        && alg_enter_fn    != NULL && alg_leave_fn    != NULL
        && alg_slot_fn     != NULL;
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
    int32_t which = alg_enter_fn ();

    atomic_store (&slot->which, (long) which);

    if (which < 0)
    {
        /* Registering was refused, so no work is run and nothing is given
         * back. The status carries the refusal for the caller to read. */
        atomic_store (&slot->status, (int) which);
        atomic_store (&slot->state, 2);
        return;
    }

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
    int32_t which;
    int32_t mine;

    if (!alg_carrier_resolve ())
    {
        return -1;
    }

    /* ASK WHETHER THIS THREAD IS ALREADY REGISTERED BEFORE ENTERING, because
     * `alg_carrier_enter` is idempotent: a thread that already holds a slot is
     * answered that slot rather than given a new one. Leaving it then gives
     * away a slot this call did not acquire -- and on the main execution that
     * is main's own, which goes off the collector's roster permanently and is
     * re-issued to the next fresh thread.
     *
     * Measured on 0.8.4: this shape took main's slot from 0 to -1 on its first
     * call and never returned it, and a fresh thread afterwards was handed
     * slot 0. It was in every program that reached the carrier path, because
     * the verdict asks this once per process. A collection does not mark an
     * execution that is not on the roster.
     */
    mine = alg_slot_fn ();

    if (mine >= 0)
    {
        return (int64_t) mine;
    }

    which = alg_enter_fn ();

    /* A refusal is answered, not entered, so there is nothing to give back.
     * Leaving a slot that was never taken is how this went wrong twice. */
    if (which < 0)
    {
        return (int64_t) which;
    }

    alg_leave_fn (which);

    return (int64_t) which;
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

/* ------------------------------------------------- the carrier pool ------ */

/* A fixed set of carriers taking handed-off work from one queue.
 *
 * The pool is what `CarrierStart` is not: a carrier per piece of work costs a
 * thread per task, which for the background work this exists to serve -- many
 * small jobs -- is most of the cost. Here the carriers are started once and the
 * work is what moves.
 *
 * Only Integers are shared across the boundary. The queue holds handles from
 * `Handoff` and nothing else, so no guest value and no guest collection is
 * touched by two carriers at once: the policy above this may be written in
 * Algol-24 against per-thread state, and the hand-over itself cannot be,
 * because a guest List mutated from two carriers has no defined meaning.
 *
 * A worker waiting for work is REGISTERED AND IDLE, which is the exact case the
 * blocking declaration exists for: a collection started from another carrier
 * waits on `parked + blocking`, and a carrier asleep on a condition variable
 * reaches no safe point and would never answer. So the wait is declared, and
 * this is the first place in this library where that declaration is
 * load-bearing rather than inert -- the thirteen in the shims are made from a
 * carrier that never collects, and these are not.
 */

#define ALG_POOL_QUEUE 256
#define ALG_POOL_MAX    16

/* One pool carrier.
 *
 * `which` is atomic for the same reason `alg_carrier_slot`'s is: the worker
 * writes it and the calling execution reads it through `pool_which`, with
 * nothing ordering the two. It was a plain `int64_t` here when this struct was
 * written, because the pool was added after the single-carrier path and did not
 * inherit its care -- found by asking the core's own question of this file,
 * whether anything here was written while one carrier ran at a time.
 */
struct alg_pool_worker
{
#ifdef _WIN32
    HANDLE    thread;
#else
    pthread_t thread;
#endif
    atomic_llong which;         /* the carrier slot the runtime gave it */
    int          live;
};

static struct alg_pool_worker alg_pool_workers[ALG_POOL_MAX];

/* One piece of queued work, and what to put right if it is cut short.
 *
 * Running out of stack ends a body where it stands: nothing in the guest can
 * catch it and no `finally` runs, so the cell that says the work has ended is
 * never set and a latch it held is never dropped. This file is what is left to
 * do both. Either cell may be -1 for none.
 */
struct alg_pool_item
{
    int32_t handle;
    int64_t cell;
    int64_t latch;
};

static struct alg_pool_item alg_pool_ring[ALG_POOL_QUEUE];
static int     alg_pool_head  = 0;     /* next to take */
static int     alg_pool_count = 0;     /* how many are waiting */
static int     alg_pool_size  = 0;     /* how many carriers are running */
static int     alg_pool_stop  = 0;

static atomic_int alg_pool_ran;        /* pieces of work that have returned */
static atomic_int alg_pool_raised;     /* pieces that answered `raised` */

#ifdef _WIN32
static CRITICAL_SECTION   alg_pool_lock;
static CONDITION_VARIABLE alg_pool_wake;
static int                alg_pool_ready = 0;

static void alg_pool_init_once (void)
{
    if (!alg_pool_ready)
    {
        InitializeCriticalSection (&alg_pool_lock);
        InitializeConditionVariable (&alg_pool_wake);
        alg_pool_ready = 1;
    }
}

static void alg_pool_acquire (void) { EnterCriticalSection (&alg_pool_lock); }
static void alg_pool_release (void) { LeaveCriticalSection (&alg_pool_lock); }

/* Waits for the queue to change. Called with the lock held, as a condition
 * variable requires, and inside `alg_pool_take`'s blocking span. */
static void alg_pool_wait (void)
{
    SleepConditionVariableCS (&alg_pool_wake, &alg_pool_lock, INFINITE);
}

static void alg_pool_signal (void)    { WakeConditionVariable (&alg_pool_wake); }
static void alg_pool_signal_all (void) { WakeAllConditionVariable (&alg_pool_wake); }
#else
static pthread_mutex_t alg_pool_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  alg_pool_wake = PTHREAD_COND_INITIALIZER;

static void alg_pool_init_once (void) { }
static void alg_pool_acquire (void) { pthread_mutex_lock (&alg_pool_lock); }
static void alg_pool_release (void) { pthread_mutex_unlock (&alg_pool_lock); }

static void alg_pool_wait (void)
{
    pthread_cond_wait (&alg_pool_wake, &alg_pool_lock);
}

static void alg_pool_signal (void)     { pthread_cond_signal (&alg_pool_wake); }
static void alg_pool_signal_all (void) { pthread_cond_broadcast (&alg_pool_wake); }
#endif

/* Takes the next piece of work, with a handle of 0 when the pool is stopping.
 *
 * 0 can stand for "nothing" because `Handoff` never answers it -- the core made
 * that guarantee precisely so a cell holding no work cannot name the first
 * thing parked.
 *
 * The blocking span goes around the lock and never inside it. Leaving a span
 * waits for a collection to end, the collection waits for every carrier that is
 * neither parked nor blocking, and one of those may be in a submit waiting for
 * this lock: a worker that left the span holding it stopped all three for good.
 * Nothing in here touches a guest value, so the whole of it may be one span.
 */
static struct alg_pool_item alg_pool_take (void)
{
    struct alg_pool_item item = { 0, -1, -1 };

    alg_blocking (1);
    alg_pool_acquire ();

    while (alg_pool_count == 0 && !alg_pool_stop)
    {
        alg_pool_wait ();
    }

    if (alg_pool_count > 0)
    {
        item = alg_pool_ring[alg_pool_head];
        alg_pool_head = (alg_pool_head + 1) % ALG_POOL_QUEUE;
        alg_pool_count -= 1;
    }

    alg_pool_release ();
    alg_blocking (0);

    return item;
}

/* Defined with the rest of the cells, below. */
int64_t alg_libthreads_cell_claim (int64_t cell, int64_t expected,
                                   int64_t desired);

/* A pool carrier: register once, run work until the pool stops, deregister.
 *
 * The work is run with the lock RELEASED. Holding it across guest code would
 * serialise the pool down to one carrier and, worse, hold a lock across a
 * collection.
 */
static void alg_pool_body (struct alg_pool_worker *worker)
{
    struct alg_pool_item item;

    int32_t which = alg_enter_fn ();

    atomic_store (&worker->which, (long long) which);

    if (which < 0)
    {
        return;
    }

    while ((item = alg_pool_take ()).handle != 0)
    {
        if (alg_call_fn (item.handle) != 0)
        {
            atomic_fetch_add (&alg_pool_raised, 1);

            /* The latch holds its owner's slot plus one, so this frees it only
             * where the body that was cut short is the one that had it. Before
             * the cell, so that whoever sees the work ended can take it. */
            alg_libthreads_cell_claim (item.latch, (int64_t) which + 1, 0);
            alg_libthreads_cell_claim (item.cell, 0, 2);
        }

        atomic_fetch_add (&alg_pool_ran, 1);
    }

    alg_leave_fn (which);
}

#ifdef _WIN32
static DWORD WINAPI alg_pool_trampoline (LPVOID arg)
{
    alg_pool_body ((struct alg_pool_worker *) arg);
    return 0;
}
#else
static void *alg_pool_trampoline (void *arg)
{
    alg_pool_body ((struct alg_pool_worker *) arg);
    return NULL;
}
#endif

/* How many carriers this machine could usefully run, clamped to the pool's
 * table, and 1 where the host will not say.
 *
 * The pool would otherwise have to be sized by a guess, and a guess is wrong on
 * both a laptop and a build machine. Clamped rather than refused so a caller
 * asking for one per core gets a defined answer on a host with more cores than
 * the table has slots.
 */
int64_t alg_libthreads_cpu_count (void)
{
    long count;

#ifdef _WIN32
    SYSTEM_INFO info;

    GetSystemInfo (&info);
    count = (long) info.dwNumberOfProcessors;
#else
    count = sysconf (_SC_NPROCESSORS_ONLN);
#endif

    if (count < 1)             count = 1;
    if (count > ALG_POOL_MAX)  count = ALG_POOL_MAX;

    return (int64_t) count;
}

/* Starts Count carriers and answers how many are running, or a negative
 * reason: -1 no carrier primitives, -2 a pool is already running, -3 the host
 * refused the first thread.
 *
 * A count outside 1..16 is clamped rather than refused, so a caller asking for
 * one per core on a machine with many gets a defined answer.
 */
int64_t alg_libthreads_pool_start (int64_t count)
{
    int i;

    if (!alg_carrier_resolve ())
    {
        return -1;
    }

    alg_pool_init_once ();

    alg_pool_acquire ();
    if (alg_pool_size != 0)
    {
        alg_pool_release ();
        return -2;
    }

    if (count < 1)            count = 1;
    if (count > ALG_POOL_MAX) count = ALG_POOL_MAX;

    alg_pool_stop  = 0;
    alg_pool_head  = 0;
    alg_pool_count = 0;
    atomic_store (&alg_pool_ran, 0);
    atomic_store (&alg_pool_raised, 0);
    alg_pool_release ();

    for (i = 0; i < (int) count; i += 1)
    {
        atomic_store (&alg_pool_workers[i].which, -1);
        alg_pool_workers[i].live  = 1;

#ifdef _WIN32
        alg_pool_workers[i].thread = CreateThread (NULL, 0, alg_pool_trampoline,
                                                   &alg_pool_workers[i], 0, NULL);
        if (alg_pool_workers[i].thread == NULL)
        {
            alg_pool_workers[i].live = 0;
            break;
        }
#else
        if (pthread_create (&alg_pool_workers[i].thread, NULL,
                            alg_pool_trampoline, &alg_pool_workers[i]) != 0)
        {
            alg_pool_workers[i].live = 0;
            break;
        }
#endif
    }

    if (i == 0)
    {
        return -3;
    }

    alg_pool_acquire ();
    alg_pool_size = i;
    alg_pool_release ();

    return (int64_t) i;
}

/* Puts the work at Handle on the pool's queue, answering 0, or -1 with no pool
 * running and -2 with the queue full.
 *
 * Never waits. A full queue is the caller's to deal with, because the thing a
 * caller would do instead -- block until there is room -- is the one thing this
 * unit's model forbids.
 *
 * Where the work does not return, Cell goes from 0 to 2 and Latch is freed if
 * the work had it; -1 for either asks for nothing.
 */
int64_t alg_libthreads_pool_submit_job (int64_t handle, int64_t cell,
                                        int64_t latch)
{
    struct alg_pool_item item;

    item.handle = (int32_t) handle;
    item.cell   = cell;
    item.latch  = latch;

    alg_pool_acquire ();

    if (alg_pool_size == 0 || alg_pool_stop)
    {
        alg_pool_release ();
        return -1;
    }

    if (alg_pool_count == ALG_POOL_QUEUE)
    {
        alg_pool_release ();
        return -2;
    }

    alg_pool_ring[(alg_pool_head + alg_pool_count) % ALG_POOL_QUEUE] = item;
    alg_pool_count += 1;

    alg_pool_signal ();
    alg_pool_release ();

    return 0;
}

/* The same for work with nothing to put right. */
int64_t alg_libthreads_pool_submit (int64_t handle)
{
    return alg_libthreads_pool_submit_job (handle, -1, -1);
}

/* How many pieces of work the pool has finished, and how many of those
 * answered `raised`. 0 asks the first, anything else the second.
 */
int64_t alg_libthreads_pool_ran (int64_t which)
{
    return which == 0 ? (int64_t) atomic_load (&alg_pool_ran)
                      : (int64_t) atomic_load (&alg_pool_raised);
}

/* How many pieces are still queued, not counting any being run.
 */
int64_t alg_libthreads_pool_queued (void)
{
    int64_t queued;

    alg_pool_acquire ();
    queued = (int64_t) alg_pool_count;
    alg_pool_release ();

    return queued;
}

/* Stops the pool, waits for every carrier to deregister and answers how many
 * were stopped.
 *
 * Work still queued is abandoned rather than drained: a caller that wanted it
 * finished waits for the count first, and draining here would make the stop
 * unbounded. Blocking is declared for the joins, which are unbounded in the
 * length of whatever work is in flight.
 */
int64_t alg_libthreads_pool_stop (void)
{
    int i;
    int size;

    alg_pool_acquire ();
    size = alg_pool_size;
    if (size == 0)
    {
        alg_pool_release ();
        return 0;
    }
    alg_pool_stop = 1;
    alg_pool_signal_all ();
    alg_pool_release ();

    alg_blocking (1);
    for (i = 0; i < size; i += 1)
    {
        if (alg_pool_workers[i].live)
        {
#ifdef _WIN32
            WaitForSingleObject (alg_pool_workers[i].thread, INFINITE);
            CloseHandle (alg_pool_workers[i].thread);
#else
            pthread_join (alg_pool_workers[i].thread, NULL);
#endif
            alg_pool_workers[i].live = 0;
        }
    }
    alg_blocking (0);

    alg_pool_acquire ();
    alg_pool_size  = 0;
    alg_pool_count = 0;
    alg_pool_head  = 0;
    alg_pool_release ();

    return (int64_t) size;
}

/* Which of the runtime's carriers the pool's Nth worker took, or -1.
 *
 * The evidence that the pool really is several carriers rather than one doing
 * the work in turn, which a correct set of answers cannot distinguish.
 */
int64_t alg_libthreads_pool_which (int64_t n)
{
    if (n < 0 || n >= ALG_POOL_MAX)
    {
        return -1;
    }

    return (int64_t) atomic_load (&alg_pool_workers[n].which);
}

/* ------------------------------------------------ interlocked cells ----- */

/* Cells that several carriers may read and write without tearing, addressed by
 * index rather than by address.
 *
 * `CLAUDE.md` forbids any foreign function here answering a pointer, from H-2 --
 * a String returned from C borrows its bytes -- so no address crosses. The
 * cells live here and a caller names one by its index, following `sound`'s own
 * precedent: `soundffi.c` owns `clips[MAX_CLIPS]` and `LoadSound` answers a slot
 * with -1 for a full table. That also guarantees the alignment an atomic needs,
 * which a Buffer carries no promise of.
 *
 * `Claim` is the one that matters and the reason this exists: a thread has to
 * be owned by exactly one carrier, and a read followed by a write cannot
 * establish that -- measured in this library, twelve additions to a guest
 * global across four carriers landing as eleven. A compare-exchange is one
 * step, so exactly one of several carriers can win the same cell.
 */

#define ALG_CELLS_MAX 256

static atomic_llong alg_cells[ALG_CELLS_MAX];
static atomic_int   alg_cells_taken[ALG_CELLS_MAX];

/* Takes an unused cell, sets it to Initial and answers its index, or -1 when
 * the table is full.
 */
int64_t alg_libthreads_cell_new (int64_t initial)
{
    int i;

    for (i = 0; i < ALG_CELLS_MAX; i += 1)
    {
        int expected = 0;

        if (atomic_compare_exchange_strong (&alg_cells_taken[i], &expected, 1))
        {
            atomic_store (&alg_cells[i], (long long) initial);
            return (int64_t) i;
        }
    }

    return -1;
}

/* Gives a cell back. Answers 1 where one was given back and 0 otherwise, so a
 * double release is visible rather than silent.
 */
int64_t alg_libthreads_cell_free (int64_t cell)
{
    int expected = 1;

    if (cell < 0 || cell >= ALG_CELLS_MAX)
    {
        return 0;
    }

    return atomic_compare_exchange_strong (&alg_cells_taken[cell], &expected, 0)
         ? 1 : 0;
}

/* What the cell holds, or 0 for an index that names none. */
int64_t alg_libthreads_cell_read (int64_t cell)
{
    if (cell < 0 || cell >= ALG_CELLS_MAX)
    {
        return 0;
    }

    return (int64_t) atomic_load (&alg_cells[cell]);
}

/* Adds Delta and answers what the cell held BEFORE the addition, or 0 for an
 * index that names none.
 *
 * The old value rather than the new one, because that is what lets a caller
 * take a distinct ticket: two carriers adding one each get two different
 * answers, where the new value can be read by both.
 */
int64_t alg_libthreads_cell_add (int64_t cell, int64_t delta)
{
    if (cell < 0 || cell >= ALG_CELLS_MAX)
    {
        return 0;
    }

    return (int64_t) atomic_fetch_add (&alg_cells[cell], (long long) delta);
}

/* Puts Desired in the cell if and only if it holds Expected, answering 1 where
 * it did and 0 where it did not or the index names no cell.
 *
 * The whole point of this file. Exactly one of any number of carriers offering
 * the same Expected can win.
 */
int64_t alg_libthreads_cell_claim (int64_t cell, int64_t expected,
                                   int64_t desired)
{
    long long want = (long long) expected;

    if (cell < 0 || cell >= ALG_CELLS_MAX)
    {
        return 0;
    }

    return atomic_compare_exchange_strong (&alg_cells[cell], &want,
                                           (long long) desired) ? 1 : 0;
}

/* Puts Value in the cell and answers what it held, or 0 for an index that names
 * none.
 */
int64_t alg_libthreads_cell_swap (int64_t cell, int64_t value)
{
    if (cell < 0 || cell >= ALG_CELLS_MAX)
    {
        return 0;
    }

    return (int64_t) atomic_exchange (&alg_cells[cell], (long long) value);
}
