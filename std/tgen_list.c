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
