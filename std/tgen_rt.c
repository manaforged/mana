#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    const char *path;
    unsigned long long pos;
} TgenWhere;

_Thread_local TgenWhere tgen_where = {"", 0};

static int tgen_argc = 0;
static char **tgen_argv = 0;

static FILE *stream(int64_t err) {
    return err ? stderr : stdout;
}

__attribute__((weak)) int64_t tgen_wtab[3] = {0, 0, 0};
__attribute__((weak)) int64_t tgen_wtab_n = 0;

static int tgen_where_at(uintptr_t pc, TgenWhere *found) {
    int64_t count = tgen_wtab_n;
    if (count < 2 || pc <= (uintptr_t)tgen_wtab[0] || pc > (uintptr_t)tgen_wtab[3 * (count - 1)]) {
        return 0;
    }
    int64_t low = 0;
    int64_t high = count - 1;
    while (low < high) {
        int64_t mid = (low + high + 1) / 2;
        if ((uintptr_t)tgen_wtab[3 * mid] < pc) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    if (tgen_wtab[3 * low + 2] == 0) {
        return 0;
    }
    found->path = (const char *)(intptr_t)tgen_wtab[3 * low + 1];
    found->pos = (unsigned long long)tgen_wtab[3 * low + 2];
    return 1;
}

static TgenWhere tgen_locate(void) {
    TgenWhere found = tgen_where;
    void **frame = __builtin_frame_address(0);
    for (int depth = 0; frame && depth < 512; depth++) {
        if (tgen_where_at((uintptr_t)frame[1], &found)) {
            return found;
        }
        void **next = frame[0];
        if (next <= frame || (char *)next - (char *)frame > (1 << 24)) {
            break;
        }
        frame = next;
    }
    return tgen_where;
}

void tgen_die(const char *message) {
    fflush(stdout);
    TgenWhere where = tgen_locate();
    if (where.pos) {
        fprintf(stderr, "%s at %s:%llu:%llu\n", message, where.path,
            where.pos >> 16, where.pos & 0xffffu);
    } else {
        fprintf(stderr, "mana: %s\n", message);
    }
    exit(1);
}

void tgen_unimpl(const char *what) {
    fflush(stdout);
    fprintf(stderr, "mana: %s\n", what);
    exit(2);
}

void tgen_put_i64(int64_t value, int64_t err) {
    fprintf(stream(err), "%lld", (long long)value);
}

static int encode_char(char *b, int64_t code) {
    if (code < 0x80) {
        b[0] = (char)code;
        return 1;
    }
    if (code < 0x800) {
        b[0] = (char)(0xC0 | (code >> 6));
        b[1] = (char)(0x80 | (code & 63));
        return 2;
    }
    if (code < 0x10000) {
        b[0] = (char)(0xE0 | (code >> 12));
        b[1] = (char)(0x80 | ((code >> 6) & 63));
        b[2] = (char)(0x80 | (code & 63));
        return 3;
    }
    b[0] = (char)(0xF0 | (code >> 18));
    b[1] = (char)(0x80 | ((code >> 12) & 63));
    b[2] = (char)(0x80 | ((code >> 6) & 63));
    b[3] = (char)(0x80 | (code & 63));
    return 4;
}

void tgen_put_char(int64_t code, int64_t err) {
    char b[4];
    fwrite(b, 1, (size_t)encode_char(b, code), stream(err));
}

void tgen_put_u64(uint64_t value, int64_t err) {
    fprintf(stream(err), "%llu", (unsigned long long)value);
}

static int shortest(char *b, size_t n, double x, int single) {
    int p;
    int len = 0;
    for (p = 1; p <= 17; p++) {
        len = snprintf(b, n, "%.*g", p, x);
        if (single ? strtof(b, 0) == (float)x : strtod(b, 0) == x) {
            break;
        }
    }
    return len;
}

void tgen_put_f64(double value, int64_t err) {
    char b[40];
    fwrite(b, 1, (size_t)shortest(b, sizeof b, value, 0), stream(err));
}

void tgen_put_f32(double value, int64_t err) {
    char b[40];
    fwrite(b, 1, (size_t)shortest(b, sizeof b, value, 1), stream(err));
}

void tgen_put_bool(int64_t value, int64_t err) {
    fputs(value & 1 ? "true" : "false", stream(err));
}

void tgen_put_nl(int64_t err) {
    fputc('\n', stream(err));
}

void tgen_put_space(int64_t err) {
    fputc(' ', stream(err));
}

typedef struct {
    char *p;
    int64_t len;
    int64_t cap;
} Buf;

typedef void (*Each)(void *);

static char empty_text[1] = {0};

static int64_t retain(int64_t *h) {
    return __atomic_add_fetch(h, 1, __ATOMIC_RELAXED);
}

static int64_t release(int64_t *h) {
    int64_t left = __atomic_sub_fetch(h, 1, __ATOMIC_ACQ_REL);
    if (left < 0) {
        tgen_die("reference count underflow");
    }
    return left;
}

static int unique(int64_t *h) {
    return __atomic_load_n(h, __ATOMIC_ACQUIRE) == 1;
}

static int64_t *header(const Buf *b) {
    return (int64_t *)b->p - 1;
}

static void *grab(int64_t bytes) {
    int64_t *h = malloc((size_t)(8 + bytes));
    if (!h) {
        tgen_die("out of memory");
    }
    h[0] = 1;
    return h + 1;
}

void tgen_buf_share(Buf *b) {
    if (b->p && b->cap > 0) {
        retain(header(b));
    }
}

void tgen_str_drop(Buf *b) {
    if (b->p && b->cap > 0 && release(header(b)) == 0) {
        free(header(b));
    }
    b->p = 0;
    b->len = 0;
    b->cap = 0;
}

void tgen_str_new(Buf *out, const char *bytes, int64_t n) {
    out->p = grab(n + 1);
    memcpy(out->p, bytes, (size_t)n);
    out->p[n] = 0;
    out->len = n;
    out->cap = n + 1;
}

void tgen_str_concat(Buf *out, const Buf *a, const Buf *b) {
    int64_t n = a->len + b->len;
    Buf r;
    r.p = grab(n + 1);
    memcpy(r.p, a->p ? a->p : empty_text, (size_t)a->len);
    memcpy(r.p + a->len, b->p ? b->p : empty_text, (size_t)b->len);
    r.p[n] = 0;
    r.len = n;
    r.cap = n + 1;
    *out = r;
}

void tgen_str_append(Buf *s, const Buf *t) {
    int64_t need = s->len + t->len;
    if (s->cap > 0 && unique(header(s)) && s->cap > need) {
        memcpy(s->p + s->len, t->p ? t->p : empty_text, (size_t)t->len);
        s->len = need;
        s->p[need] = 0;
        return;
    }
    {
        int64_t cap = need + 1 < 2 * s->len ? 2 * s->len : need + 1;
        char *p = grab(cap);
        memcpy(p, s->p ? s->p : empty_text, (size_t)s->len);
        memcpy(p + s->len, t->p ? t->p : empty_text, (size_t)t->len);
        p[need] = 0;
        tgen_str_drop(s);
        s->p = p;
        s->len = need;
        s->cap = cap;
    }
}

int64_t tgen_str_cmp(const Buf *a, const Buf *b) {
    int64_t n = a->len < b->len ? a->len : b->len;
    int c = memcmp(a->p ? a->p : empty_text, b->p ? b->p : empty_text, (size_t)n);
    if (c != 0) {
        return c < 0 ? -1 : 1;
    }
    return a->len < b->len ? -1 : a->len > b->len ? 1 : 0;
}

int64_t tgen_str_eq(const Buf *a, const Buf *b) {
    return a->len == b->len && tgen_str_cmp(a, b) == 0;
}

char *tgen_str_bytes(const Buf *s) {
    return s->p ? s->p : empty_text;
}

int64_t tgen_text_byte(const Buf *s, int64_t i) {
    if (i < 0 || i >= s->len) {
        tgen_die("text index out of bounds");
    }
    return (unsigned char)s->p[i];
}

void tgen_put_str(const Buf *s, int64_t err) {
    if (s->len > 0) {
        fwrite(s->p, 1, (size_t)s->len, stream(err));
    }
}

static void display_text(Buf *out, const char *text) {
    tgen_str_new(out, text, (int64_t)strlen(text));
}

void tgen_append_raw(Buf *s, const char *p, int64_t n) {
    Buf t;
    t.p = (char *)p;
    t.len = n;
    t.cap = 0;
    tgen_str_append(s, &t);
}

void tgen_append_quoted(Buf *s, const Buf *t) {
    tgen_append_raw(s, "\"", 1);
    tgen_str_append(s, t);
    tgen_append_raw(s, "\"", 1);
}

void tgen_append_i64(Buf *s, int64_t x) {
    char b[32];
    tgen_append_raw(s, b, snprintf(b, sizeof b, "%lld", (long long)x));
}

void tgen_append_char(Buf *s, int64_t code) {
    char b[4];
    tgen_append_raw(s, b, encode_char(b, code));
}

void tgen_append_u64(Buf *s, uint64_t x) {
    char b[32];
    tgen_append_raw(s, b, snprintf(b, sizeof b, "%llu", (unsigned long long)x));
}

void tgen_append_f64(Buf *s, double x) {
    char b[32];
    tgen_append_raw(s, b, shortest(b, sizeof b, x, 0));
}

void tgen_append_f32(Buf *s, double x) {
    char b[40];
    tgen_append_raw(s, b, shortest(b, sizeof b, x, 1));
}

void tgen_append_bool(Buf *s, int64_t x) {
    if (x & 1) {
        tgen_append_raw(s, "true", 4);
    } else {
        tgen_append_raw(s, "false", 5);
    }
}

void tgen_main_error(Buf *s) {
    fflush(stdout);
    fprintf(stderr, "%.*s\n", (int)s->len, tgen_str_bytes(s));
    exit(1);
}

void tgen_display_i64(Buf *out, int64_t x) {
    char b[32];
    snprintf(b, sizeof b, "%lld", (long long)x);
    display_text(out, b);
}

void tgen_display_char(Buf *out, int64_t code) {
    char b[8];
    b[encode_char(b, code)] = 0;
    display_text(out, b);
}

void tgen_display_u64(Buf *out, uint64_t x) {
    char b[32];
    snprintf(b, sizeof b, "%llu", (unsigned long long)x);
    display_text(out, b);
}

void tgen_display_f64(Buf *out, double x) {
    char b[40];
    shortest(b, sizeof b, x, 0);
    display_text(out, b);
}

void tgen_display_f32(Buf *out, double x) {
    char b[40];
    shortest(b, sizeof b, x, 1);
    display_text(out, b);
}

void tgen_display_bool(Buf *out, int64_t x) {
    display_text(out, x & 1 ? "true" : "false");
}

#include "tgen_list.c"

void tgen_process_args(Buf *out) {
    int i;
    Buf list = {0, 0, 0};
    for (i = 0; i < tgen_argc; i++) {
        Buf item;
        tgen_str_new(&item, tgen_argv[i], (int64_t)strlen(tgen_argv[i]));
        tgen_list_push(&list, &item, (int64_t)sizeof(Buf), 0);
    }
    *out = list;
}

void tgen_process_platform(Buf *out) {
#ifdef __APPLE__
    display_text(out, "macos");
#else
    display_text(out, "linux");
#endif
}

int64_t tgen_text_float_valid(const Buf *s, int64_t bits) {
    char b[128];
    char *end = 0;
    if (s->len == 0 || s->len >= (int64_t)sizeof b || (bits != 32 && bits != 64)) {
        return 0;
    }
    memcpy(b, tgen_str_bytes(s), (size_t)s->len);
    b[s->len] = 0;
    if (strlen(b) != (size_t)s->len) {
        return 0;
    }
    double v;
    errno = 0;
    if (bits == 32) {
        v = strtof(b, &end);
    } else {
        v = strtod(b, &end);
    }
    if (end != b + s->len || isinf(v)) {
        return 0;
    }
    return !(errno == ERANGE && v == 0);
}

double tgen_text_float(const Buf *s) {
    char b[128];
    if (s->len == 0 || s->len >= (int64_t)sizeof b) {
        return 0;
    }
    memcpy(b, tgen_str_bytes(s), (size_t)s->len);
    b[s->len] = 0;
    return strtod(b, 0);
}

void tgen_panic(const Buf *message) {
    fflush(stdout);
    fprintf(stderr, "%.*s", (int)message->len, tgen_str_bytes(message));
    TgenWhere where = tgen_locate();
    if (where.pos) {
        fprintf(stderr, " at %s:%llu:%llu", where.path, where.pos >> 16, where.pos & 0xffffu);
    }
    fputc('\n', stderr);
    exit(1);
}

int64_t tgen_errno(void) {
    return errno;
}

int64_t tgen_utf8_check(const unsigned char *p, int64_t len) {
    int64_t i = 0;
    while (i < len) {
        unsigned char c = p[i];
        if (c < 0x80) {
            i++;
            continue;
        }
        int64_t need;
        uint32_t code;
        uint32_t least;
        if (c >= 0xC2 && c <= 0xDF) {
            need = 1;
            code = c & 0x1F;
            least = 0x80;
        } else if (c >= 0xE0 && c <= 0xEF) {
            need = 2;
            code = c & 0x0F;
            least = 0x800;
        } else if (c >= 0xF0 && c <= 0xF4) {
            need = 3;
            code = c & 0x07;
            least = 0x10000;
        } else {
            return i;
        }
        if (i + need >= len) {
            return i;
        }
        for (int64_t k = 1; k <= need; k++) {
            if ((p[i + k] & 0xC0) != 0x80) {
                return i;
            }
            code = (code << 6) | (p[i + k] & 0x3F);
        }
        if (code < least || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
            return i;
        }
        i += need + 1;
    }
    return -1;
}

int64_t tgen_stat(const char *path, int64_t *out) {
    struct stat info;
    if (stat(path, &info) != 0) {
        return errno;
    }
    out[0] = (int64_t)info.st_size;
    out[1] = S_ISREG(info.st_mode) ? 1 : S_ISDIR(info.st_mode) ? 2 : 3;
    out[2] = (int64_t)info.st_mtime;
    return 0;
}

const char *tgen_dir_next(void *dir) {
    struct dirent *entry = readdir((DIR *)dir);
    return entry ? entry->d_name : 0;
}

#include "tgen_thread.c"
#include "tgen_sync.c"

extern void tgen_entry(void);

#ifdef __APPLE__
int main(int argc, char **argv) {
    setvbuf(stdout, 0, _IOLBF, 0);
    tgen_argc = argc;
    tgen_argv = argv;
    tgen_entry();
    fflush(stdout);
    return 0;
}
#else
void tgen_start(int argc, char **argv) {
    setvbuf(stdout, 0, _IOLBF, 0);
    tgen_argc = argc;
    tgen_argv = argv;
    tgen_entry();
    fflush(stdout);
    exit(0);
}
#endif
