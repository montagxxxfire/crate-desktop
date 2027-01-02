// one thread only
#pragma once
typedef int __gthread_key_t; typedef int __gthread_once_t; typedef int __gthread_mutex_t; typedef int __gthread_recursive_mutex_t;
#define __GTHREAD_ONCE_INIT 0
#define __GTHREAD_MUTEX_INIT 0
#define __GTHREAD_RECURSIVE_MUTEX_INIT 0
static inline int __gthread_active_p() { return 0; } static inline int __gthread_mutex_lock (__gthread_mutex_t*) { return 0; } static inline int __gthread_mutex_unlock (__gthread_mutex_t*) { return 0; }
