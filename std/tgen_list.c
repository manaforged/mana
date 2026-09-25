void tgen_list_drop(Buf *l, int64_t size, Each drop) {
    if (l->p && release(header(l)) == 0) {
        int64_t i;
        if (drop) {
            for (i = 0; i < l->len; i++) {
                drop(l->p + i * size);
            }
        }
        free(header(l));
    }
    l->p = 0;
    l->len = 0;
    l->cap = 0;
}

void tgen_list_unique(Buf *l, int64_t size, Each share) {
    char *p;
    int64_t i;
    if (!l->p || unique(header(l))) {
        return;
    }
    p = grab(l->cap * size);
    memcpy(p, l->p, (size_t)(l->len * size));
    if (share) {
        for (i = 0; i < l->len; i++) {
            share(p + i * size);
        }
    }
    release(header(l));
    l->p = p;
}

void tgen_list_push(Buf *l, const void *item, int64_t size, Each share) {
    tgen_list_unique(l, size, share);
    if (l->len >= l->cap) {
        int64_t cap = l->cap ? l->cap * 2 : 8;
        char *p = grab(cap * size);
        if (l->p) {
            memcpy(p, l->p, (size_t)(l->len * size));
            free(header(l));
        }
        l->p = p;
        l->cap = cap;
    }
    memcpy(l->p + l->len * size, item, (size_t)size);
    l->len++;
}

void tgen_list_reserve(Buf *l, int64_t count, int64_t size, Each share) {
    int64_t cap;
    char *p;
    if (count < 0) {
        tgen_die("negative list capacity");
    }
    tgen_list_unique(l, size, share);
    if (l->len + count <= l->cap) {
        return;
    }
    cap = l->cap ? l->cap : 8;
    while (cap < l->len + count) {
        cap = cap * 2;
    }
    p = grab(cap * size);
    if (l->p) {
        memcpy(p, l->p, (size_t)(l->len * size));
        free(header(l));
    }
    l->p = p;
    l->cap = cap;
}

int64_t tgen_list_extend_raw(Buf *l, const void *data, int64_t count) {
    if (count <= 0) {
        return 0;
    }
    tgen_list_reserve(l, count, 1, 0);
    memcpy(l->p + l->len, data, (size_t)count);
    l->len += count;
    return 0;
}

void tgen_list_take(Buf *out, Buf *l) {
    *out = *l;
    l->p = 0;
    l->len = 0;
    l->cap = 0;
}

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

void tgen_array_fill(char *dst, const void *item, int64_t count, int64_t size) {
    int64_t i;
    for (i = 0; i < count; i++) {
        memcpy(dst + i * size, item, (size_t)size);
    }
}

void *tgen_array_at(char *p, int64_t i, int64_t count, int64_t size) {
    if (i < 0 || i >= count) {
        tgen_die("index out of bounds");
    }
    return p + i * size;
}

void tgen_elem_set(char *slot, const void *item, int64_t size, Each drop) {
    if (drop) {
        drop(slot);
    }
    memcpy(slot, item, (size_t)size);
}

void tgen_elems_swap(char *p, int64_t count, int64_t i, int64_t j, int64_t size) {
    char *a;
    char *b;
    int64_t k;
    if (i < 0 || i >= count || j < 0 || j >= count) {
        tgen_die("index out of bounds");
    }
    a = p + i * size;
    b = p + j * size;
    for (k = 0; k < size && i != j; k++) {
        char t = a[k];
        a[k] = b[k];
        b[k] = t;
    }
}

void tgen_slice_range(Buf *s, int64_t start, int64_t end, int64_t size) {
    if (start < 0 || end < start || end > s->len) {
        tgen_die("slice range out of bounds");
    }
    s->p = s->p + start * size;
    s->len = end - start;
}

void *tgen_list_at(Buf *l, int64_t i, int64_t size) {
    if (i < 0 || i >= l->len) {
        tgen_die("list index out of bounds");
    }
    return l->p + i * size;
}

void tgen_list_pop(Buf *l, int64_t size, Each drop, Each share) {
    if (l->len == 0) {
        tgen_die("cannot pop empty list");
    }
    tgen_list_unique(l, size, share);
    l->len--;
    if (drop) {
        drop(l->p + l->len * size);
    }
}

void tgen_list_set(Buf *l, int64_t i, const void *item, int64_t size, Each drop, Each share) {
    if (i < 0 || i >= l->len) {
        tgen_die("list index out of bounds");
    }
    tgen_list_unique(l, size, share);
    if (drop) {
        drop(l->p + i * size);
    }
    memcpy(l->p + i * size, item, (size_t)size);
}

void tgen_list_swap(Buf *l, int64_t i, int64_t j, int64_t size, Each share) {
    char *a;
    char *b;
    int64_t k;
    if (i < 0 || i >= l->len || j < 0 || j >= l->len) {
        tgen_die("list index out of bounds");
    }
    if (i == j) {
        return;
    }
    tgen_list_unique(l, size, share);
    a = l->p + i * size;
    b = l->p + j * size;
    for (k = 0; k < size; k++) {
        char t = a[k];
        a[k] = b[k];
        b[k] = t;
    }
}

void tgen_list_insert(Buf *l, int64_t i, const void *item, int64_t size, Each share) {
    if (i < 0 || i > l->len) {
        tgen_die("list index out of bounds");
    }
    tgen_list_push(l, item, size, share);
    memmove(l->p + (i + 1) * size, l->p + i * size, (size_t)((l->len - 1 - i) * size));
    memcpy(l->p + i * size, item, (size_t)size);
}

void tgen_list_remove(void *out, Buf *l, int64_t i, int64_t size, Each share) {
    if (i < 0 || i >= l->len) {
        tgen_die("list index out of bounds");
    }
    tgen_list_unique(l, size, share);
    memcpy(out, l->p + i * size, (size_t)size);
    memmove(l->p + i * size, l->p + (i + 1) * size, (size_t)((l->len - i - 1) * size));
    l->len--;
}

typedef struct {
    void *code;
    char *env;
} Fn;

void *tgen_env_new(int64_t size, Each drop) {
    int64_t *h = malloc((size_t)(16 + size));
    if (!h) {
        tgen_die("out of memory");
    }
    h[0] = 1;
    h[1] = (int64_t)(intptr_t)drop;
    memset(h + 2, 0, (size_t)size);
    return h + 2;
}

void tgen_fn_share(Fn *f) {
    if (f->env) {
        retain((int64_t *)f->env - 2);
    }
}

void tgen_fn_drop(Fn *f) {
    if (f->env) {
        int64_t *h = (int64_t *)f->env - 2;
        if (release(h) == 0) {
            Each drop = (Each)(intptr_t)h[1];
            if (drop) {
                drop(f->env);
            }
            free(h);
        }
    }
    f->code = 0;
    f->env = 0;
}
