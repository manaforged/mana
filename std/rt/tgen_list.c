

typedef struct {
    void *p;
    Each drop;
} TgenKept;

static _Thread_local TgenKept *tgen_kept;
static _Thread_local int64_t tgen_kept_len;
static _Thread_local int64_t tgen_kept_cap;

int64_t tgen_pool_mark(void) {
    return tgen_kept_len;
}

void *tgen_pool_keep(const void *value, int64_t size, Each drop) {
    void *p = malloc((size_t)(size > 0 ? size : 1));
    if (!p) {
        tgen_die("out of memory");
    }
    memcpy(p, value, (size_t)size);
    if (tgen_kept_len == tgen_kept_cap) {
        int64_t cap = tgen_kept_cap ? tgen_kept_cap * 2 : 16;
        TgenKept *grown = realloc(tgen_kept, (size_t)cap * sizeof(TgenKept));
        if (!grown) {
            tgen_die("out of memory");
        }
        tgen_kept = grown;
        tgen_kept_cap = cap;
    }
    tgen_kept[tgen_kept_len].p = p;
    tgen_kept[tgen_kept_len].drop = drop;
    tgen_kept_len++;
    return p;
}

void tgen_pool_release(int64_t mark) {
    while (tgen_kept_len > mark) {
        TgenKept item;
        tgen_kept_len--;
        item = tgen_kept[tgen_kept_len];
        if (item.drop) {
            item.drop(item.p);
        }
        free(item.p);
    }
}

typedef struct {
    void *code;
    char *env;
} Fn;

void tgen_list_push(Buf *l, const void *item, int64_t size, Each share);
void tgen_fn_drop(Fn *f);
