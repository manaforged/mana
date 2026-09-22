#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <crt_externs.h>
#else
extern char **__environ;
#endif

typedef struct Val {
    int kind;
    int tag;
    int64_t i;
    char *s;
    struct Val *items;
    int n;
    int cap;
    struct Val *ref;
} Val;

_Static_assert(sizeof(Val) == 48, "Val must be 48 bytes");

static int mana_argc = 0;
static char **mana_argv = 0;

typedef struct {
    int64_t allocs;
    int64_t alloc_bytes;
    int64_t live_bytes;
    int64_t peak_bytes;
    int64_t cow_copies;
    int64_t cow_bytes;
} ManaStats;

static ManaStats mana_stats;
static char mana_scratch[64];

const char *mana_where_path = 0;
unsigned long long mana_where_pos = 0;

int64_t mana_global(int64_t id) {
    switch (id) {
    case 0:
        return (int64_t)&mana_stats;
    case 1:
        return (int64_t)mana_scratch;
    case 2:
        return (int64_t)stdout;
    case 3:
        return (int64_t)stderr;
    case 4:
        return (int64_t)mana_argc;
    case 5:
        return (int64_t)mana_argv;
    case 6:
        return (int64_t)&mana_where_pos;
    case 7:
        return (int64_t)&mana_where_path;
    case 8:
#ifdef __APPLE__
        return 1;
#else
        return 0;
#endif
    default:
        return 0;
    }
}

int64_t mana_fop(int64_t op, int64_t a, int64_t b) {
    double x;
    double y;
    int64_t r;
    memcpy(&x, &a, 8);
    memcpy(&y, &b, 8);
    switch (op) {
    case 0:
        x = x + y;
        break;
    case 1:
        x = x - y;
        break;
    case 2:
        x = x * y;
        break;
    case 3:
        x = x / y;
        break;
    case 4:
        x = -x;
        break;
    case 5:
        return x == y;
    case 6:
        return x != y;
    case 7:
        return x < y;
    case 8:
        return x <= y;
    case 9:
        return x > y;
    case 10:
        return x >= y;
    case 11:
        x = (double)a;
        break;
    case 12:
        x = (double)(uint64_t)a;
        break;
    case 13:
        return (int64_t)x;
    default:
        return 0;
    }
    memcpy(&r, &x, 8);
    return r;
}

int64_t mana_uop(int64_t op, int64_t a, int64_t b) {
    uint64_t x = (uint64_t)a;
    uint64_t y = (uint64_t)b;
    switch (op) {
    case 0:
        return (int64_t)(x + y);
    case 1:
        return (int64_t)(x - y);
    case 2:
        return (int64_t)(x * y);
    case 3:
        return (int64_t)(x / y);
    case 4:
        return (int64_t)(x % y);
    case 5:
        return x < y;
    case 6:
        return x <= y;
    case 7:
        return x > y;
    case 8:
        return x >= y;
    default:
        return 0;
    }
}

int64_t mana_fmt_i(char *b, int64_t x) {
    return (int64_t)snprintf(b, 32, "%lld", (long long)x);
}

int64_t mana_fmt_u(char *b, int64_t x) {
    return (int64_t)snprintf(b, 32, "%llu", (unsigned long long)x);
}

int64_t mana_fmt_g(char *b, int64_t x) {
    double f;
    memcpy(&f, &x, 8);
    return (int64_t)snprintf(b, 32, "%g", f);
}

int64_t mana_ptreq(int64_t a, int64_t b) {
    return a == b;
}

void mana_callf(Val *out, int64_t f, Val *a, Val *b) {
    void (*call)(Val *, Val *, Val *) = (void (*)(Val *, Val *, Val *))f;
    call(out, a, b);
}

int64_t mana_fvalid(const char *p, int64_t w) {
    char *end = 0;
    errno = 0;
    if (p[0] == 0 || (w != 32 && w != 64)) {
        return 0;
    }
    if (w == 32) {
        strtof(p, &end);
    } else {
        strtod(p, &end);
    }
    return end == p + strlen(p) && errno != ERANGE;
}

typedef struct {
    const char *name;
    int64_t calls;
    int64_t self_ns;
    int64_t total_ns;
    int64_t alloc_bytes;
    int64_t cow_bytes;
} ProfEntry;

typedef struct {
    int64_t slot;
    int64_t start;
    int64_t child_ns;
    int64_t alloc0;
    int64_t cow0;
} ProfFrame;

static ProfEntry *prof_entries;
static int64_t prof_cap;
static ProfFrame prof_stack[65536];
static int prof_sp;
static int prof_live;

static int64_t prof_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static int prof_cmp(const void *a, const void *b) {
    const ProfEntry *x = a;
    const ProfEntry *y = b;
    if (x->self_ns != y->self_ns) {
        return x->self_ns < y->self_ns ? 1 : -1;
    }
    return 0;
}

static void prof_report(void) {
    int64_t i;
    int64_t shown = 0;
    ProfEntry *sorted;
    fprintf(stderr, "mana stats: allocs=%lld bytes=%lld live=%lld peak=%lld "
        "cow=%lld cow_bytes=%lld\n",
        (long long)mana_stats.allocs,
        (long long)mana_stats.alloc_bytes,
        (long long)mana_stats.live_bytes,
        (long long)mana_stats.peak_bytes,
        (long long)mana_stats.cow_copies,
        (long long)mana_stats.cow_bytes);
    if (!prof_entries) {
        return;
    }
    sorted = malloc(sizeof(ProfEntry) * (size_t)prof_cap);
    if (!sorted) {
        return;
    }
    memcpy(sorted, prof_entries, sizeof(ProfEntry) * (size_t)prof_cap);
    qsort(sorted, (size_t)prof_cap, sizeof(ProfEntry), prof_cmp);
    fprintf(stderr, "%-40s %10s %12s %12s %12s %12s\n",
        "function", "calls", "self ms", "total ms", "alloc MB", "cow MB");
    for (i = 0; i < prof_cap && shown < 25; i++) {
        ProfEntry *e = sorted + i;
        if (!e->name || e->calls == 0) {
            continue;
        }
        fprintf(stderr, "%-40s %10lld %12.3f %12.3f %12.3f %12.3f\n",
            e->name,
            (long long)e->calls,
            (double)e->self_ns / 1e6,
            (double)e->total_ns / 1e6,
            (double)e->alloc_bytes / 1e6,
            (double)e->cow_bytes / 1e6);
        shown++;
    }
    free(sorted);
}

void mana_prof_enter(Val *o, const char *name, int64_t slot) {
    ProfFrame *f;
    (void)o;
    prof_live = 1;
    if (slot >= prof_cap) {
        int64_t nc = prof_cap ? prof_cap * 2 : 256;
        ProfEntry *ne;
        while (nc <= slot) {
            nc *= 2;
        }
        ne = realloc(prof_entries, sizeof(ProfEntry) * (size_t)nc);
        if (!ne) {
            return;
        }
        memset(ne + prof_cap, 0, sizeof(ProfEntry) * (size_t)(nc - prof_cap));
        prof_entries = ne;
        prof_cap = nc;
    }
    if (!prof_entries[slot].name) {
        prof_entries[slot].name = name;
    }
    if (prof_sp >= 65536) {
        return;
    }
    f = prof_stack + prof_sp++;
    f->slot = slot;
    f->child_ns = 0;
    f->alloc0 = mana_stats.alloc_bytes;
    f->cow0 = mana_stats.cow_bytes;
    f->start = prof_now();
}

void mana_prof_leave(Val *o, int64_t slot) {
    ProfFrame *f;
    int64_t total;
    ProfEntry *e;
    (void)o;
    if (prof_sp <= 0) {
        return;
    }
    f = prof_stack + --prof_sp;
    total = prof_now() - f->start;
    if (f->slot >= 0 && f->slot == slot && f->slot < prof_cap) {
        e = prof_entries + slot;
        e->calls++;
        e->total_ns += total;
        e->self_ns += total - f->child_ns;
        e->alloc_bytes += mana_stats.alloc_bytes - f->alloc0;
        e->cow_bytes += mana_stats.cow_bytes - f->cow0;
    }
    if (prof_sp > 0) {
        prof_stack[prof_sp - 1].child_ns += total;
    }
}

static int stats_want(void) {
    static int cached = -1;
    if (cached < 0) {
        cached = getenv("MANA_STATS") ? 1 : 0;
    }
    return cached;
}

static int prof_flushed;

void prof_flush(void) {
    if (prof_flushed) {
        return;
    }
    prof_flushed = 1;
    if (prof_live || stats_want()) {
        prof_report();
    }
}

void mana_die(const char *m) {
    if (mana_where_pos) {
        fprintf(stderr, "%s at %s:%llu:%llu\n", m, mana_where_path,
            mana_where_pos >> 16, mana_where_pos & 0xffffu);
    } else {
        fprintf(stderr, "mana: %s\n", m);
    }
    exit(1);
}

void mana_oom(void) {
    mana_die("out of memory");
}

extern void mana_entry(Val *out);

#ifndef __APPLE__
void mana_set_args(int64_t argc, char **argv, char **envp) {
    mana_argc = (int)argc;
    mana_argv = argv;
    __environ = envp;
}
#endif

int main(int argc, char **argv) {
    Val r;
    mana_argc = argc;
    mana_argv = argv;
    memset(&r, 0, sizeof(r));
    mana_entry(&r);
    prof_flush();
    return 0;
}
