/*
 *	dlfcn.h — Empty stub for SCCE (no dynamic loading).
 */
#ifndef SCCE_DLFCN_STUB_H
#define SCCE_DLFCN_STUB_H

#define RTLD_NOW	0
#define RTLD_LAZY	0

static inline void *dlopen(const char *f, int m)  { (void)f; (void)m; return (void *)0; }
static inline void *dlsym(void *h, const char *s)  { (void)h; (void)s; return (void *)0; }
static inline int dlclose(void *h)                  { (void)h; return 0; }
static inline char *dlerror(void)                   { return "dlopen not supported on SCCE"; }

#endif
