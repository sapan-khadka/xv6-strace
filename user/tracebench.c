#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/syscall.h"

enum { NCALLS = 50000 };

int
main(void)
{
  int i;
  int t0, t1, t2, t3;

  trace(0);
  t0 = uptime();
  for(i = 0; i < NCALLS; i++)
    getpid();
  t1 = uptime();

  trace(1 << SYS_getpid);
  t2 = uptime();
  for(i = 0; i < NCALLS; i++)
    getpid();
  t3 = uptime();

  printf("tracebench: %d getpid() calls\n", NCALLS);
  printf("tracebench: ticks without tracing: %d\n", t1 - t0);
  printf("tracebench: ticks with tracing:    %d\n", t3 - t2);
  if(t1 > t0 && t3 >= t2){
    int base = t1 - t0;
    int traced = t3 - t2;
    printf("tracebench: overhead ticks: %d\n", traced - base);
    if(base > 0)
      printf("tracebench: ratio traced/base: %d.%d\n",
             traced / base, (traced * 10 / base) % 10);
  }

  trace(0);
  exit(0);
}
