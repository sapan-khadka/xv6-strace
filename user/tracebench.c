#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/syscall.h"

int
main(int argc, char *argv[])
{
  int n = 100;
  int i;
  int start, baseline, traced;

  if (argc > 2) {
    fprintf(2, "Usage: tracebench [calls]\n");
    exit(1);
  }

  if (argc == 2) {
    n = 0;
    for (i = 0; argv[1][i]; i++) {
      char c = argv[1][i];
      if (c < '0' || c > '9') {
        fprintf(2, "Invalid call count\n");
        exit(1);
      }
      n = n * 10 + (c - '0');
      if (n > 10000) {
        fprintf(2, "Maximum is 10000 calls\n");
        exit(1);
      }
    }
  }

  if (n < 1) {
    fprintf(2, "Minimum is 1 call\n");
    exit(1);
  }

  if (trace(0) < 0)
    exit(1);

  start = uptime();

  for (i = 0; i < n; i++)
    getpid();

  baseline = uptime() - start;

  if (trace(1U << SYS_getpid) < 0)
    exit(1);

  start = uptime();

  for (i = 0; i < n; i++)
    getpid();

  traced = uptime() - start;

  if (trace(0) < 0)
    exit(1);

  printf("\n===== TRACE BENCHMARK =====\n");
  printf("Calls per mode: %d\n", n);
  printf("Baseline ticks: %d\n", baseline);
  printf("Traced ticks: %d\n", traced);
  printf("Difference: %d ticks\n", traced - baseline);

  if (baseline > 0) {
    printf("Ratio: %d.%dx\n",
           traced / baseline,
           (traced * 10 / baseline) % 10);
  } else {
    printf("Ratio unavailable: baseline below timer resolution\n");
  }

  printf("Includes kernel console logging overhead.\n");
  printf("tracebench: completed\n");

  exit(0);
}
