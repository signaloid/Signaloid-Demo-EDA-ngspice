/*
 *	pthread.h — Stub for SCCE (single-threaded, no real pthreads).
 *
 *	SCCE's newlib already provides pthread types in <sys/_pthreadtypes.h>
 *	(included via <sys/types.h>).  This header adds only the macros and
 *	no-op function declarations that ngspice's sharedspice.c requires.
 */

#ifndef SCCE_PTHREAD_STUB_H
#define SCCE_PTHREAD_STUB_H

#include <sys/types.h>

#ifndef PTHREAD_COND_INITIALIZER
#define PTHREAD_COND_INITIALIZER	0
#endif

#ifndef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER	0
#endif

static inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)   { (void)m; (void)a; return 0; }
static inline int pthread_mutex_destroy(pthread_mutex_t *m)                              { (void)m; return 0; }
static inline int pthread_mutex_lock(pthread_mutex_t *m)                                 { (void)m; return 0; }
static inline int pthread_mutex_unlock(pthread_mutex_t *m)                               { (void)m; return 0; }

static inline int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)      { (void)c; (void)a; return 0; }
static inline int pthread_cond_destroy(pthread_cond_t *c)                                { (void)c; return 0; }
static inline int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)               { (void)c; (void)m; return 0; }
static inline int pthread_cond_signal(pthread_cond_t *c)                                 { (void)c; return 0; }
static inline int pthread_cond_broadcast(pthread_cond_t *c)                              { (void)c; return 0; }

static inline int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg)
{
	(void)t; (void)a; (void)f; (void)arg;
	return 0;
}

static inline int pthread_join(pthread_t t, void **r)          { (void)t; (void)r; return 0; }
static inline int pthread_detach(pthread_t t)                  { (void)t; return 0; }
static inline pthread_t pthread_self(void)                     { return 0; }
static inline void pthread_exit(void *r)                       { (void)r; }

#endif /* SCCE_PTHREAD_STUB_H */
