#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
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

void tgen_flush(void);
void tgen_write_out(const char *bytes, int64_t n, int64_t err);

static int tgen_argc = 0;
static char **tgen_argv = 0;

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
    tgen_flush();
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
    tgen_flush();
    fprintf(stderr, "mana: %s\n", what);
    exit(2);
}

typedef struct {
    char *p;
    int64_t len;
    int64_t cap;
} Buf;

typedef void (*Each)(void *);

void tgen_buf_share(Buf *b);
void tgen_str_drop(Buf *b);
void tgen_str_new(Buf *out, const char *bytes, int64_t n);
void tgen_str_concat(Buf *out, const Buf *a, const Buf *b);
void tgen_str_append(Buf *s, const Buf *t);
int64_t tgen_str_cmp(const Buf *a, const Buf *b);
int64_t tgen_str_eq(const Buf *a, const Buf *b);
char *tgen_str_bytes(const Buf *s);
int64_t tgen_text_byte(const Buf *s, int64_t i);
void tgen_append_quoted(Buf *s, const Buf *t);
int64_t tgen_utf8_check(const unsigned char *p, int64_t len);

static void display_text(Buf *out, const char *text) {
    tgen_str_new(out, text, (int64_t)strlen(text));
}

void tgen_main_error(Buf *s) {
    tgen_flush();
    fprintf(stderr, "%.*s\n", (int)s->len, tgen_str_bytes(s));
    exit(1);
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

void tgen_panic(const Buf *message) {
    tgen_flush();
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
    tgen_argc = argc;
    tgen_argv = argv;
    tgen_entry();
    tgen_flush();
    return 0;
}
#else
void tgen_start(int argc, char **argv) {
    tgen_argc = argc;
    tgen_argv = argv;
    tgen_entry();
    tgen_flush();
    exit(0);
}
#endif
