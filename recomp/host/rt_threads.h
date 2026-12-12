/* Thread primitives. Natively these are pthreads. Under Emscripten the host is single-threaded: guest threads are
 * recorded and their start routines are never run, which is enough for the boot path (the engine's threads only
 * start work after the window exists). */
#pragma once

#ifdef __EMSCRIPTEN__
typedef int rt_mutex_t;
typedef int rt_cond_t;
typedef int rt_thread_t;
typedef int rt_attr_t;

static inline void rt_mutex_init(rt_mutex_t* m) { *m = 0; }
static inline void rt_mutex_init_recursive(rt_mutex_t* m) { *m = 0; }
static inline void rt_mutex_lock(rt_mutex_t* m) { (void)m; }
static inline void rt_mutex_unlock(rt_mutex_t* m) { (void)m; }
static inline void rt_mutex_destroy(rt_mutex_t* m) { (void)m; }
static inline void rt_cond_init(rt_cond_t* v) { *v = 0; }
static inline void rt_cond_broadcast(rt_cond_t* v) { (void)v; }
static inline void rt_cond_timedwait(rt_cond_t* v, rt_mutex_t* m, void* ts) { (void)v; (void)m; (void)ts; }
#define RT_HAS_THREADS 0
#else
#include <pthread.h>
typedef pthread_mutex_t rt_mutex_t;
typedef pthread_cond_t rt_cond_t;
typedef pthread_t rt_thread_t;
typedef pthread_attr_t rt_attr_t;

static inline void rt_mutex_init(rt_mutex_t* m) { pthread_mutex_init(m, 0); }
static inline void rt_mutex_init_recursive(rt_mutex_t* m) {
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(m, &a);
    pthread_mutexattr_destroy(&a);
}
static inline void rt_mutex_lock(rt_mutex_t* m) { pthread_mutex_lock(m); }
static inline void rt_mutex_unlock(rt_mutex_t* m) { pthread_mutex_unlock(m); }
static inline void rt_mutex_destroy(rt_mutex_t* m) { pthread_mutex_destroy(m); }
static inline void rt_cond_init(rt_cond_t* v) { pthread_cond_init(v, 0); }
static inline void rt_cond_broadcast(rt_cond_t* v) { pthread_cond_broadcast(v); }
static inline void rt_cond_timedwait(rt_cond_t* v, rt_mutex_t* m, void* ts) {
    pthread_cond_timedwait(v, m, (const struct timespec*)ts);
}
#define RT_HAS_THREADS 1
#endif
