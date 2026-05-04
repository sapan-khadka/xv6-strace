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
  int pfd[2];
  char buf[16];

  // Test 1: trace write() only
  mask = 1 << SYS_write;
  if(trace(mask) < 0){
    fprintf(2, "test_trace: trace() failed\n");
    exit(1);
  }
  write(1, "hello\n", 6);   // logged
  getpid();                  // NOT logged

  // Test 2: trace fork() and read() - use pipe so read doesn't block
  pipe(pfd);
  mask = (1 << SYS_fork) | (1 << SYS_read);
  trace(mask);

  pid = fork();
  if(pid == 0){
    close(pfd[1]);
    read(pfd[0], buf, 1);   // child reads from pipe - logged
    close(pfd[0]);
    exit(0);
  }
  close(pfd[0]);
  write(pfd[1], "x", 1);   // unblock the child
  close(pfd[1]);
  wait(0);

  // Test 3: disable tracing
  trace(0);
  write(1, "this should not be traced\n", 26);

  printf("test_trace: all tests passed\n");
  exit(0);
}
