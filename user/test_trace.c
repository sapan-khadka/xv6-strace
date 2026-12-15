#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/syscall.h"
#include "user/user.h"

static void
check(int condition, const char *message)
{
  if (!condition) {
    fprintf(2, "FAIL: %s\n", message);
    exit(1);
  }
}

int
main(void)
{
  int fd[2];
  int pid;
  int status;
  char buf;

  printf("TEST 1: Selective tracing\n");

  check(trace(1U << SYS_write) == 0, "enable write tracing");
  check(write(1, "hello\n", 6) == 6, "write");
  check(getpid() > 0, "getpid");

  check(trace(0) == 0, "reset tracing");

  printf("TEST 2: Child trace inheritance\n");

  check(pipe(fd) == 0, "create pipe");
  check(write(fd[1], "a", 1) == 1, "write pipe");
  check(trace((1U << SYS_fork) | (1U << SYS_read)) == 0,
        "enable fork and read tracing");

  pid = fork();
  check(pid >= 0, "fork");

  if (pid == 0) {
    close(fd[1]);
    check(read(fd[0], &buf, 1) == 1, "child read");
    check(buf == 'a', "child data");
    close(fd[0]);
    exit(0);
  }

  close(fd[0]);
  close(fd[1]);

  check(wait(&status) == pid, "wait");
  check(status == 0, "child exit status");

  check(trace(0) == 0, "disable tracing");

  printf("TEST 3: Tracing disabled\n");

  pid = fork();
  check(pid >= 0, "untraced fork");

  if (pid == 0)
    exit(0);

  check(wait(&status) == pid, "untraced wait");
  check(status == 0, "untraced child status");
  printf("This should not be traced\n");

  printf("test_trace: all functional checks passed\n");
  exit(0);
}
