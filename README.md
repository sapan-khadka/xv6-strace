# xv6-strace — System Call Tracing for xv6 RISC-V

**CS380 Final Project · Southeast Missouri State University · Spring 2026**
**Project team:** Sapan Khadka, Swopnil Dahal, Nazha Hossain

This academic project extends the [MIT xv6 RISC-V teaching operating system](https://github.com/mit-pdos/xv6-riscv) with a selective, per-process system-call tracing facility. It implements `trace(int mask)`, adds kernel-side logging after selected system calls return, and preserves tracing configuration across `fork()`.

> **Attribution:** The operating system is xv6, created and maintained by its upstream contributors; the tracing changes are a course-project extension. This repository retains the original `README`, `LICENSE`, and upstream Git history. The team members are credited above; individual development responsibilities are not assigned here without a confirmed breakdown.

## Features

- **Selective tracing:** Set bit `N` in a mask to trace system call number `N`.
- **Per-process configuration:** A trace mask is stored in each process's `struct proc`.
- **Fork inheritance:** A child inherits its parent's tracing mask.
- **On-demand disable:** Call `trace(0)` to stop logging for the current process.
- **Demonstration and regression test:** `test_trace` checks expected syscall behavior, trace-mask inheritance, and disabling tracing.
- **Configurable benchmark:** `tracebench [calls]` compares coarse xv6 timer ticks for untraced versus traced `getpid()` calls; results include kernel console logging overhead.

Example trace output (process IDs depend on the run):

```text
pid 3: syscall write
pid 3: syscall fork
pid 4: syscall read
```

## Requirements and build

You need a RISC-V cross-compiler, GNU Make, Perl, `bc`, and `qemu-system-riscv64` on your `PATH`. The project was built and run on Apple Silicon macOS with `riscv64-elf-gcc` 16.1.0 and QEMU 11.0.0.

On macOS with Homebrew, use a compatible RISC-V ELF toolchain and QEMU. On Linux, install a RISC-V cross-toolchain, QEMU's RISC-V system emulator, and the supporting build tools. Package names differ by distribution.

From the repository root, build and boot:

```bash
make TOOLPREFIX=riscv64-elf- qemu
```

If your compiler uses another prefix, adjust `TOOLPREFIX` or let the Makefile detect it. The repository's `.vscode/tasks.json` also contains an xv6 QEMU task; verify the toolchain prefix on your machine before using it.

**Exit QEMU:** Press **Ctrl+A**, release the keys, and then press **X**. Do not run another QEMU instance against the same `fs.img`: the Makefile intentionally no longer kills other processes to unlock the image. Stop an existing instance before rebuilding or reusing its disk image.

## Using the tracer

From the xv6 shell (`$` prompt), run:

```text
test_trace
tracebench 10
tracebench 100
```

In an xv6 user program, include `user/user.h` and `kernel/syscall.h`:

```c
trace(1U << SYS_write);                  // trace write() calls
trace((1U << SYS_fork) | (1U << SYS_read)); // trace fork() and read()
trace(0);                                // disable tracing
```

The kernel reports selected calls in this form:

```text
pid <process-id>: syscall <name>
```

The trace logger runs **after a system-call handler returns**. It logs the syscall name and PID, **not** arguments, return values, execution time, or complete Linux `strace` output. A non-returning `exit()` call, for example, is not logged by this post-handler mechanism.

## Implementation map

| File | Responsibility |
| --- | --- |
| `kernel/proc.h` | Adds `trace_mask` to `struct proc`. |
| `kernel/proc.c` | Initializes the mask for a new process and copies it on `fork()`. |
| `kernel/syscall.h` | Assigns `SYS_trace` syscall number 22. |
| `kernel/syscall.c` | Registers `sys_trace`, names supported calls, and conditionally prints trace messages after dispatch. |
| `kernel/sysproc.c` | Implements `sys_trace()` by updating the calling process's mask. |
| `user/user.h`, `user/usys.pl` | Exposes the user-level `trace()` syscall interface. |
| `user/test_trace.c` | Exercises selective tracing, child inheritance, and disabling tracing. |
| `user/tracebench.c` | Runs a configurable timing demonstration. |
| `scripts/verify_trace.py` | Checks the expected trace sequence in a captured QEMU log. |
| `Makefile` | Builds the user programs; does not terminate existing QEMU processes. |

See [Architecture](docs/ARCHITECTURE.md) and [Verified test results](docs/TEST_RESULTS.md) for details.

## Verification

The following checks were run locally on December 14, 2026:

- `make TOOLPREFIX=riscv64-elf- kernel/kernel fs.img` completed with exit status `0`.
- `test_trace` printed the expected `write`, `fork`, and child `read` messages, and completed its functional assertions.
- A following fork while tracing was disabled produced no additional `fork` message in the captured log.
- `tracebench 10`, `tracebench 100`, and `tracebench 1001` emitted 10, 100, and 1,001 `getpid` messages respectively.
- `tracebench 0`, `tracebench -5`, `tracebench abc`, and `tracebench 10001` were correctly rejected.
- The stock xv6 `usertests -q` suite reported `ALL TESTS PASSED`.
- `scripts/verify_trace.py` passed on a QEMU session containing `test_trace` and `tracebench 10`.

Reproduce the focused verifier by capturing one dedicated QEMU session containing **exactly** `test_trace` followed by `tracebench 10`:

```bash
make TOOLPREFIX=riscv64-elf- qemu 2>&1 | tee /tmp/xv6-trace.log
# Run test_trace and tracebench 10 inside xv6, then exit QEMU.
python3 scripts/verify_trace.py /tmp/xv6-trace.log
```

The verifier checks the captured trace sequence and completion markers; it is **not** a comprehensive automated test of all xv6 behavior. A separate full xv6 regression run is documented in [Test Results](docs/TEST_RESULTS.md).

## Benchmark interpretation

`tracebench` defaults to 100 calls. It accepts a decimal count from 1 through 10,000. With 10 and 100 calls, both baseline and traced runs registered 0 timer ticks, below the measurement resolution. With 1,001 calls, both measured 1 tick. These observations **do not demonstrate zero tracing overhead**: scheduling variation, coarse xv6 ticks, and console logging dominate or confound the measurement. The benchmark is for observation and teaching, not a statistically defensible microbenchmark.

## Scope and acknowledgments

This is a **course-project extension of MIT xv6**, not an implementation of xv6 from scratch and not a production operating-system tracing tool. Credits for the underlying system and copyright terms remain in [`README`](README) and [`LICENSE`](LICENSE). The added tracer is an educational demonstration of syscall dispatch, per-process state, and fork inheritance.
