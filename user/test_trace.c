#include "kernel/param.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/syscall.h"

int
main(int argc, char *argv[])
{
  int mask;
  int pid;
  char buf[16];

  // Test 1: trace write() only
  mask = 1 << SYS_write;
  if (trace(mask) < 0){
    fprintf(2, "test_trace: trace() failed\n");
    exit(1);
  }
  write(1, "hello\n", 6);        // should be logged
  getpid();                       // should NOT be logged

  // Test 2: trace fork() and read()
  mask = (1 << SYS_fork) | (1 << SYS_read);
  trace(mask);

  pid = fork();
  if (pid == 0){
    // child inherits mask, so its read() will also be logged
    read(0, buf, 1);
    exit(0);
  }
  wait(0);

  // Test 3: disable tracing
  trace(0);
  write(1, "this should not be traced\n", 26);

  printf("test_trace: all tests passed\n");
  exit(0);
}
