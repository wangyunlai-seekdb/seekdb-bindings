// Copyright (c) 2026 OceanBase. SPDX-License-Identifier: Apache-2.0
#pragma once
#include <cstdio>
#include <cstdlib>
#include <pthread.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define OB_LIKELY(x) (x)
#define OB_UNLIKELY(x) (x)
#define COMMON_LOG(...) ((void)0)
#define DEFER(...) auto deferred_##__LINE__ = ScopeExit{[&] { __VA_ARGS__; }}

template <typename Function> struct ScopeExit {
  Function function;
  ~ScopeExit() { function(); }
};
template <typename Function> ScopeExit(Function) -> ScopeExit<Function>;

inline bool &in_hook() {
  static bool active = false;
  return active;
}

inline size_t worker_stack_override = 0;

inline int probe_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                                void *(*entry)(void *), void *arg) {
  if (worker_stack_override == 0) {
    return pthread_create(thread, attr, entry, arg);
  }
  pthread_attr_t controlled;
  int result = pthread_attr_init(&controlled);
  if (result == 0) {
    result = pthread_attr_setstacksize(&controlled, worker_stack_override);
    if (result == 0) {
      result = pthread_create(thread, &controlled, entry, arg);
    }
    pthread_attr_destroy(&controlled);
  }
  return result;
}
