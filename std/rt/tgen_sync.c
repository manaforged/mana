#ifdef __APPLE__
#include <os/lock.h>
typedef os_unfair_lock TgenLock;
static inline void tgen_lock(TgenLock *lock) {
    os_unfair_lock_lock(lock);
}
static inline void tgen_unlock(TgenLock *lock) {
    os_unfair_lock_unlock(lock);
}
#else
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>
typedef uint32_t TgenLock;
static inline void tgen_lock(TgenLock *lock) {
    uint32_t seen = 0;
    if (__atomic_compare_exchange_n(lock, &seen, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) {
        return;
    }
    if (seen != 2) {
        seen = __atomic_exchange_n(lock, 2, __ATOMIC_ACQUIRE);
    }
    while (seen != 0) {
        syscall(SYS_futex, lock, FUTEX_WAIT_PRIVATE, 2, 0, 0, 0);
        seen = __atomic_exchange_n(lock, 2, __ATOMIC_ACQUIRE);
    }
}
static inline void tgen_unlock(TgenLock *lock) {
    if (__atomic_exchange_n(lock, 0, __ATOMIC_RELEASE) == 2) {
        syscall(SYS_futex, lock, FUTEX_WAKE_PRIVATE, 1, 0, 0, 0);
    }
}
#endif

typedef struct {
    int64_t refs;
    TgenLock lock;
    pthread_rwlock_t rw;
    int has_rw;
} TgenSync;

void *tgen_box_new(int64_t size) {
    void *box = malloc((size_t)(size > 8 ? size : 8));
    if (!box) {
        tgen_die("out of memory");
    }
    return box;
}

int64_t tgen_sync_new(int64_t kind) {
    TgenSync *sync = calloc(1, sizeof(TgenSync));
    if (!sync) {
        tgen_die("out of memory");
    }
    sync->refs = 1;
    if (kind == 1) {
        pthread_rwlock_init(&sync->rw, 0);
        sync->has_rw = 1;
    }
    return (int64_t)(intptr_t)sync;
}

int64_t tgen_sync_share(int64_t handle) {
    TgenSync *sync = (TgenSync *)(intptr_t)handle;
    __atomic_add_fetch(&sync->refs, 1, __ATOMIC_RELAXED);
    return handle;
}

int64_t tgen_sync_release(int64_t handle) {
    TgenSync *sync = (TgenSync *)(intptr_t)handle;
    int64_t left = __atomic_sub_fetch(&sync->refs, 1, __ATOMIC_RELEASE);
    if (left == 0) {
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
    }
    return left;
}

int64_t tgen_sync_free(int64_t handle) {
    TgenSync *sync = (TgenSync *)(intptr_t)handle;
    if (sync->has_rw) {
        pthread_rwlock_destroy(&sync->rw);
    }
    free(sync);
    return 0;
}

int64_t tgen_mutex_lock(int64_t handle) {
    tgen_lock(&((TgenSync *)(intptr_t)handle)->lock);
    return 0;
}

int64_t tgen_mutex_unlock(int64_t handle) {
    tgen_unlock(&((TgenSync *)(intptr_t)handle)->lock);
    return 0;
}

int64_t tgen_rw_read(int64_t handle) {
    pthread_rwlock_rdlock(&((TgenSync *)(intptr_t)handle)->rw);
    return 0;
}

int64_t tgen_rw_write(int64_t handle) {
    pthread_rwlock_wrlock(&((TgenSync *)(intptr_t)handle)->rw);
    return 0;
}

int64_t tgen_rw_unlock(int64_t handle) {
    pthread_rwlock_unlock(&((TgenSync *)(intptr_t)handle)->rw);
    return 0;
}
