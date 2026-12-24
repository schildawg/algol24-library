/* Foreign code for `profiler`: finding the runtime's profile and calling it.
 *
 * The runtime exports five entry points since 0.9.0 -- `alg_profile_start`,
 * `_stop`, `_mark`, `_write` and `_reset` -- and algol.h declares each as
 * answering an `int32_t`: 1 where it did something, 0 where the build has no
 * profiler and 2 where it failed.
 *
 * They are LOOKED UP BY NAME here rather than declared. A declared symbol the
 * running program lacks would stop this file loading on every release before
 * 0.9.0, and a unit whose whole purpose is optional must not cost a program
 * its start. Absent, each function below answers 0, which is the runtime's
 * own word for "no profiler", so the unit cannot tell an old release from a
 * build that left the profiler out and has no need to.
 *
 * A looked-up symbol is not an undefined one, so this file needs no
 * `-undefined dynamic_lookup` and cannot acquire that flag's mid-run
 * `missing symbol called`. `dlsym` itself is always there, the thing that
 * loaded this file having done so with `dlopen`.
 *
 * Each call goes through a pointer of the header's exact type and the answer
 * is widened HERE, in C, where the width is known. The unit declares an
 * Integer and reads 0, 1 or 2; had it declared the runtime's function
 * directly as anything wider than 32 bits it would have read whatever sat in
 * the upper half.
 *
 * An address is kept once found and is never set back to NULL, so a reader
 * sees either NULL, and looks again harmlessly, or a pointer it can call. An
 * absent symbol is looked for on every call, which costs a failed lookup and
 * is paid only by a program profiling where there is nothing to profile.
 */

#define _XOPEN_SOURCE 700
#define _DARWIN_C_SOURCE

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

typedef int32_t (*plain_fn) (void);
typedef int32_t (*text_fn)  (const char *);

/* Writes the address of a symbol of the running program into `into`, or
 * leaves it alone where the program has none by that name.
 *
 * Through a `void **` because ISO C has no conversion from an object pointer
 * to a function pointer, and this is the spelling POSIX gives for `dlsym`.
 */
static void find (const char *name, void **into)
{
#ifdef _WIN32
    void *found = (void *) GetProcAddress (GetModuleHandleA (NULL), name);
#else
    void *found = dlsym (RTLD_DEFAULT, name);
#endif

    if (found != NULL) *into = found;
}

static int64_t call_plain (plain_fn *kept, const char *name)
{
    plain_fn fn = *kept;

    if (fn == NULL)
    {
        find (name, (void **) &fn);

        if (fn == NULL) return 0;

        *kept = fn;
    }

    return (int64_t) fn ();
}

static int64_t call_text (text_fn *kept, const char *name, const char *text)
{
    /* A wrong caller gets a defined answer: nothing to hand over is a
     * failure, whether or not there is a profiler to hand it to. */
    if (text == NULL) return 2;

    text_fn fn = *kept;

    if (fn == NULL)
    {
        find (name, (void **) &fn);

        if (fn == NULL) return 0;

        *kept = fn;
    }

    return (int64_t) fn (text);
}

static plain_fn start_fn = NULL;
static plain_fn stop_fn  = NULL;
static plain_fn reset_fn = NULL;
static text_fn  mark_fn  = NULL;
static text_fn  write_fn = NULL;

int64_t alg_libprofiler_start (void)
{
    return call_plain (&start_fn, "alg_profile_start");
}

int64_t alg_libprofiler_stop (void)
{
    return call_plain (&stop_fn, "alg_profile_stop");
}

int64_t alg_libprofiler_reset (void)
{
    return call_plain (&reset_fn, "alg_profile_reset");
}

/* The runtime copies the label during the call, so the caller's text need
 * not outlive it. */
int64_t alg_libprofiler_mark (const char *label)
{
    return call_text (&mark_fn, "alg_profile_mark", label);
}

/* The runtime reads the path during the call alone. */
int64_t alg_libprofiler_write (const char *path)
{
    return call_text (&write_fn, "alg_profile_write", path);
}
