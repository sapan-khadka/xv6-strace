# Verified Test Results — xv6-strace

**Execution date:** December 14, 2026 (U.S. Central time)  
**Host:** Apple Silicon macOS (`arm64`)  
**Compiler:** RISC-V ELF GCC 16.1.0  
**Emulator:** QEMU 11.0.0  
**Development branch:** `portfolio-improvements` (local, not yet published when these observations were collected)

The evidence below is from actual terminal output supplied during the review. These are local results, not a claimed GitHub Actions CI run.

## Build and boot

| Check | Observed result |
| --- | --- |
| `make TOOLPREFIX=riscv64-elf- kernel/kernel fs.img` | Exit status `0` after final test and benchmark edits |
| `make TOOLPREFIX=riscv64-elf- qemu` | xv6 kernel booted and started its shell |
| `git diff --check` | No whitespace errors reported |

## Focused functionality

Running `test_trace` in xv6 printed:

```text
TEST 1: Selective tracing
hello
pid 3: syscall write
TEST 2: Child trace inheritance
pid 3: syscall fork
pid 4: syscall read
TEST 3: Tracing disabled
This should not be traced
test_trace: all functional checks passed
```

The enhanced third scenario deliberately runs another `fork()` **after** calling `trace(0)`. No additional fork trace message appeared. The `test_trace` program includes assertions for syscall return values, pipe payload, and child exit status.

A captured session with `test_trace` and `tracebench 10` passed `python3 scripts/verify_trace.py /tmp/xv6-final-runtime.log`, including the exact sequence: `write`, `fork`, `read`, followed by 10 `getpid` messages. The script checks logged behavior; it does not execute QEMU or collect evidence automatically.

## Benchmark and validation

| Command | Observed result |
| --- | --- |
| `tracebench 10` | 10 getpid traces; 0 baseline ticks, 0 traced ticks |
| `tracebench 100` | 100 getpid traces; 0 baseline ticks, 0 traced ticks |
| `tracebench 1001` | 1,001 getpid traces; 1 baseline tick, 1 traced tick |
| `tracebench 0` | Rejected: minimum is 1 call |
| `tracebench -5` | Rejected: invalid call count |
| `tracebench abc` | Rejected: invalid call count |
| `tracebench 10001` | Rejected: maximum is 10,000 calls |

The 1.0x observed ratio at 1,001 calls is **not evidence of zero tracing overhead**. `uptime()` exposes a coarse tick counter, the runs are too short to resolve small effects, and emitting trace messages adds console output overhead. No reliable absolute overhead or speedup claim is supported.

## xv6 regression suite

After the three-file initial safety/test/benchmark changes, the stock `usertests -q` suite printed `ALL TESTS PASSED`. Memory-protection cases emitted expected trap diagnostics and then reported `OK`. The final change to `test_trace.c` was subsequently built and exercised with the exact-output verifier. The full `usertests -q` suite has **not** been rerun after that final change; no kernel source was changed at that stage.

## Test coverage boundaries

- The exact-output verifier requires a clean session containing `test_trace` and `tracebench 10` and checks the expected output sequence and completion messages.
- No automated continuous-integration workflow was added for cross-compilation or QEMU.
- The full stock suite validates a wide range of xv6 behavior but does not establish proof of absence of bugs.
- Fork inheritance and disable behavior are explicitly exercised; syscall argument/return-value tracing is outside project scope.
- The `Makefile` no longer automatically kills processes that hold `fs.img`; users must stop existing QEMU instances before reuse or rebuild.

## Reproducing

```bash
make TOOLPREFIX=riscv64-elf- kernel/kernel fs.img
make TOOLPREFIX=riscv64-elf- qemu 2>&1 | tee /tmp/xv6-trace.log
# Inside xv6: test_trace; tracebench 10
# Exit QEMU with Ctrl+A, then X.
python3 scripts/verify_trace.py /tmp/xv6-trace.log
```

Run `usertests -q` **inside xv6** for broad regression coverage. It can produce many lines from intentionally invalid-memory-access tests; use the suite's final status to evaluate its outcome.
