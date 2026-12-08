#ifndef XV6_UTHREAD_H
#define XV6_UTHREAD_H

#include "kernel/types.h"

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

struct mutex {
  int locked;
};

void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
void thread_exit(void) __attribute__((noreturn));
int thread_join(int tid);
int thread_self(void);
void thread_switch(struct context *old, struct context *new);
void mutex_lock(struct mutex *m);
void mutex_unlock(struct mutex *m);

#endif
