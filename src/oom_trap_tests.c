#define OOM_TRAP
#include "arena.h"
#include "test_fork.h"
#include "utest.h"

typedef Slice(int) ints;

static void oom_trap_new_capacity(Arena* arena) {
  (void)New(arena, char, 128);
}

static void oom_trap_slice_reserve(Arena* arena) {
  ints* s = New(arena, ints);
  Reserve(arena, s, 1000);
}

static void oom_trap_overflow(Arena* arena) {
  (void)New(arena, int, PTRDIFF_MAX);
}

UTEST(oom_trap, new_capacity_traps) {
#if defined(TEST_HAVE_FORK)
  enum { size = 64 };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  pid_t pid = fork();
  ASSERT_NE(pid, (pid_t)-1);
  if (pid == 0) {
    (void)freopen("/dev/null", "w", stderr);  // keep the assertion log quiet
    oom_trap_new_capacity(arena);
    _exit(0);  // reached only if OOM_TRAP failed to trap
  }

  int status = 0;
  ASSERT_EQ(waitpid(pid, &status, 0), pid);
  ASSERT_TRUE(WIFSIGNALED(status));
#else
  UTEST_SKIP("fork is unavailable on this platform");
#endif
}

UTEST(oom_trap, slice_reserve_traps) {
#if defined(TEST_HAVE_FORK)
  enum { size = 64 };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  pid_t pid = fork();
  ASSERT_NE(pid, (pid_t)-1);
  if (pid == 0) {
    (void)freopen("/dev/null", "w", stderr);  // keep the assertion log quiet
    oom_trap_slice_reserve(arena);
    _exit(0);  // reached only if OOM_TRAP failed to trap
  }

  int status = 0;
  ASSERT_EQ(waitpid(pid, &status, 0), pid);
  ASSERT_TRUE(WIFSIGNALED(status));
#else
  UTEST_SKIP("fork is unavailable on this platform");
#endif
}

UTEST(oom_trap, overflow_traps) {
#if defined(TEST_HAVE_FORK)
  enum { size = 64 };
  byte mem[size] = {0};
  Arena arena[] = {arena_init(mem, size)};

  pid_t pid = fork();
  ASSERT_NE(pid, (pid_t)-1);
  if (pid == 0) {
    (void)freopen("/dev/null", "w", stderr);  // keep the assertion log quiet
    oom_trap_overflow(arena);
    _exit(0);  // reached only if OOM_TRAP failed to trap
  }

  int status = 0;
  ASSERT_EQ(waitpid(pid, &status, 0), pid);
  ASSERT_TRUE(WIFSIGNALED(status));
#else
  UTEST_SKIP("fork is unavailable on this platform");
#endif
}
