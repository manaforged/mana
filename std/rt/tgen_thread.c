typedef struct TgenItem {
    struct TgenItem *next;
    int64_t size;
    char bytes[];
} TgenItem;

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t ready;
    pthread_cond_t space;
    TgenItem *head;
    TgenItem *tail;
    int64_t count;
    int64_t capacity;
    int64_t refs;
    int closed;
} TgenChannel;

typedef void (*Task)(char *env);

static void *tgen_thread_main(void *arg) {
    Fn *task = arg;
    ((Task)task->code)(task->env);
    tgen_fn_drop(task);
    free(task);
    return 0;
}

int64_t tgen_thread_spawn(Fn *task) {
    pthread_t thread;
    pthread_attr_t attr;
    int rc;
    Fn *own = malloc(sizeof(Fn));
    if (!own) {
        tgen_die("out of memory");
    }
    *own = *task;
    task->code = 0;
    task->env = 0;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, (size_t)8 << 20);
    rc = pthread_create(&thread, &attr, tgen_thread_main, own);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        tgen_die("thread spawn failed");
    }
    return (int64_t)(intptr_t)thread;
}

int64_t tgen_thread_join(int64_t thread) {
    if (pthread_join((pthread_t)(intptr_t)thread, 0) != 0) {
        tgen_die("thread join failed");
    }
    return 0;
}

int64_t tgen_channel_bounded(int64_t capacity) {
    TgenChannel *channel = calloc(1, sizeof(TgenChannel));
    if (!channel) {
        tgen_die("out of memory");
    }
    pthread_mutex_init(&channel->lock, 0);
    pthread_cond_init(&channel->ready, 0);
    pthread_cond_init(&channel->space, 0);
    channel->capacity = capacity;
    channel->refs = 1;
    return (int64_t)(intptr_t)channel;
}

int64_t tgen_channel_new(void) {
    return tgen_channel_bounded(0);
}

int64_t tgen_channel_share(int64_t handle) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    __atomic_add_fetch(&channel->refs, 1, __ATOMIC_SEQ_CST);
    return handle;
}

int64_t tgen_channel_release(int64_t handle) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    return __atomic_sub_fetch(&channel->refs, 1, __ATOMIC_SEQ_CST);
}

int64_t tgen_channel_close(int64_t handle) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    pthread_mutex_lock(&channel->lock);
    channel->closed = 1;
    pthread_cond_broadcast(&channel->ready);
    pthread_cond_broadcast(&channel->space);
    pthread_mutex_unlock(&channel->lock);
    return 0;
}

int64_t tgen_channel_free(int64_t handle) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    pthread_mutex_destroy(&channel->lock);
    pthread_cond_destroy(&channel->ready);
    pthread_cond_destroy(&channel->space);
    free(channel);
    return 0;
}

void tgen_channel_send(int64_t handle, Fn *packet, int64_t size) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    TgenItem *item = malloc(sizeof(TgenItem) + (size_t)size);
    if (!item) {
        tgen_die("out of memory");
    }
    item->next = 0;
    item->size = size;
    memcpy(item->bytes, packet->env, (size_t)size);
    ((int64_t *)packet->env)[-1] = 0;
    pthread_mutex_lock(&channel->lock);
    while (channel->capacity > 0 && channel->count >= channel->capacity
        && !channel->closed) {
        pthread_cond_wait(&channel->space, &channel->lock);
    }
    if (channel->closed) {
        pthread_mutex_unlock(&channel->lock);
        tgen_die("send on a closed channel");
    }
    if (channel->tail) {
        channel->tail->next = item;
    } else {
        channel->head = item;
    }
    channel->tail = item;
    channel->count++;
    pthread_cond_signal(&channel->ready);
    pthread_mutex_unlock(&channel->lock);
}

int64_t tgen_channel_recv(int64_t handle, Fn *fill) {
    TgenChannel *channel = (TgenChannel *)(intptr_t)handle;
    TgenItem *item;
    pthread_mutex_lock(&channel->lock);
    while (!channel->head && !channel->closed) {
        pthread_cond_wait(&channel->ready, &channel->lock);
    }
    if (!channel->head) {
        pthread_mutex_unlock(&channel->lock);
        return 0;
    }
    item = channel->head;
    channel->head = item->next;
    if (!channel->head) {
        channel->tail = 0;
    }
    channel->count--;
    pthread_cond_signal(&channel->space);
    pthread_mutex_unlock(&channel->lock);
    tgen_list_push(*(Buf **)fill->env, item->bytes, item->size, 0);
    free(item);
    return 1;
}

int64_t tgen_atomic_op(int64_t op, int64_t cell, int64_t a, int64_t b) {
    int64_t *p = (int64_t *)(intptr_t)cell;
    switch (op) {
    case 0:
        return __atomic_load_n(p, __ATOMIC_SEQ_CST);
    case 1:
        __atomic_store_n(p, a, __ATOMIC_SEQ_CST);
        return 0;
    case 2:
        return __atomic_add_fetch(p, a, __ATOMIC_SEQ_CST);
    case 3:
        return __atomic_compare_exchange_n(p, &a, b, 0, __ATOMIC_SEQ_CST,
            __ATOMIC_SEQ_CST);
    default:
        return 0;
    }
}
