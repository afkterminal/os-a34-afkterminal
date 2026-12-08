#include "kernel/types.h"
#include "user.h"
#include "uthread.h"

enum thread_state {
  THREAD_UNUSED,
  THREAD_RUNNABLE,
  THREAD_EXITED
};

struct thread {
  enum thread_state state;
  void *stack;
  struct context context;
};

static struct thread threads[8];
static int current_thread;
static int initialized;

static void thread_start(void);
void thread_exit(void) __attribute__((noreturn));

void
thread_init(void)
{
  if(initialized)
    return;
  for(int i = 0; i < 8; i++) {
    threads[i].state = THREAD_UNUSED;
    threads[i].stack = 0;
  }
  threads[0].state = THREAD_RUNNABLE;
  current_thread = 0;
  initialized = 1;
}

int
thread_create(void (*fn)(void *), void *arg)
{
  int id;

  if(!initialized)
    return -1;
  for(id = 1; id < 8; id++) {
    if(threads[id].state == THREAD_UNUSED)
      break;
  }
  if(id == 8)
    return -1;

  threads[id].stack = malloc(8192);
  if(threads[id].stack == 0)
    return -1;

  uint64 top = ((uint64)threads[id].stack + 8192) & ~15ULL;
  threads[id].context.ra = (uint64)thread_start;
  threads[id].context.sp = top;
  threads[id].context.s0 = (uint64)fn;
  threads[id].context.s1 = (uint64)arg;
  threads[id].state = THREAD_RUNNABLE;
  return id;
}

static void
thread_start(void)
{
  int id = current_thread;
  void (*fn)(void *) = (void (*)(void *))threads[id].context.s0;
  void *arg = (void *)threads[id].context.s1;
  fn(arg);
  thread_exit();
}

void
thread_yield(void)
{
  if(!initialized)
    return;

  int next = -1;
  for(int n = 1; n <= 7; n++) {
    int id = (current_thread + n) % 8;
    if(id != current_thread && threads[id].state == THREAD_RUNNABLE) {
      next = id;
      break;
    }
  }
  if(next < 0)
    return;

  int old = current_thread;
  current_thread = next;
  thread_switch(&threads[old].context, &threads[next].context);
}

void
thread_exit(void)
{
  if(!initialized)
    exit(0);
  if(current_thread == 0)
    exit(0);

  threads[current_thread].state = THREAD_EXITED;
  thread_yield();
  for(;;)
    thread_yield();
}

int
thread_join(int tid)
{
  if(!initialized || tid <= 0 || tid >= 8 || tid == current_thread)
    return -1;
  if(threads[tid].state == THREAD_UNUSED)
    return -1;

  while(threads[tid].state != THREAD_EXITED)
    thread_yield();

  free(threads[tid].stack);
  threads[tid].stack = 0;
  threads[tid].state = THREAD_UNUSED;
  return 0;
}

int
thread_self(void)
{
  return initialized ? current_thread : -1;
}

void
mutex_lock(struct mutex *m)
{
  while(__sync_lock_test_and_set(&m->locked, 1))
    thread_yield();
}

void
mutex_unlock(struct mutex *m)
{
  __sync_lock_release(&m->locked);
}
