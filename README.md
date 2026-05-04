# xv6-strace

CS380 Final Project — System Call Tracing Utility for xv6  
Team: Sapan Khadka, Swopnil Dahal, Nazha Hossain  
Southeast Missouri State University, Spring 2026

## What this does

This project adds a `trace(int mask)` system call to the xv6 RISC-V operating system.
A process sets a bitmask: bit `N` enables logging when syscall number `N` runs.
When a traced syscall runs, the kernel prints **PID**, **syscall name**, the **first
argument** (register `a0` before the handler), and the **return value** (value left
in `a0` after the handler):

`<pid>: syscall <name> (<arg0>) -> <return>`

Child processes created with `fork()` inherit the parent's `trace_mask`, so both
parent and child may emit trace lines until one disables tracing with `trace(0)` or exits.

### Example (`test_trace`)

Exact PIDs depend on how many processes have run since boot; the pattern is what matters:

```
hello
3: syscall write (1) -> 6
3: syscall fork (0) -> 4
4: syscall read (3) -> 1
this should not be traced
test_trace: all tests passed
```

The child’s `read` uses a **pipe** read end (so the test never blocks on stdin); the
first argument to `read` is that fd (often `3` right after `pipe`/`fork`/`close`).

Here the parent logs `write` and `fork`; the child inherits the trace mask and logs
`read`. PIDs vary by boot; the pattern is: traced writes/fork, then child `read`, then
no lines after `trace(0)`.

**Inheritance:** Only processes that have a non-zero `trace_mask` (set with `trace()`
or inherited after `fork()`) produce these lines. The shell (`sh`) does not normally
trace anything unless it inherited a mask; in the default flow, `test_trace` sets the
mask on itself, so the lines above are from `test_trace` and its child, not from
confusion with the shell—if your PIDs differ (e.g. `3` for the first line), that is
simply how the kernel numbered processes on that boot.

## How to build and run

You need a RISC-V cross-compiler and `qemu-system-riscv64` on your `PATH`.

**Ubuntu**

```bash
sudo apt install gcc-riscv64-linux-gnu qemu-system-misc
```

**macOS (Homebrew)**

```bash
brew install riscv64-elf-gcc qemu
```

From the repo root:

```bash
make qemu
```

`make qemu` first runs **`qemu-fs-unlock`**: if anything still has `fs.img` open (usually a leftover QEMU from the last run), it is stopped so you do not get **“Failed to get write lock”** when you start again from the terminal or VS Code.

In VS Code, use **Terminal → Run Task → xv6: qemu** (see `.vscode/tasks.json`), or run `make qemu` in the integrated terminal the same way.

Once the xv6 shell appears (`$` prompt), run:

```bash
test_trace
```

Optional benchmark:

```bash
tracebench
```

To use tracing in your own programs, include `user/user.h` (and `kernel/syscall.h` if you use `SYS_*` constants) and call:

```c
trace(1 << SYS_write);   // trace write() only
trace(0);                // disable tracing
```

## Files touched for tracing

| File | Change |
|------|--------|
| `kernel/proc.h` | `int trace_mask` on `struct proc` |
| `kernel/proc.c` | Clear mask in `allocproc()`; copy on `fork()` |
| `kernel/syscall.h` | `#define SYS_trace 22` |
| `kernel/syscall.c` | `syscall_names[]`; save `a0` before dispatch; log `%d: syscall %s (%lu) -> %lu` when `((trace_mask >> num) & 1)` |
| `kernel/sysproc.c` | `sys_trace()` — sets `myproc()->trace_mask` from argument |
| `user/user.h` | `int trace(int);` |
| `user/usys.pl` | `entry("trace")` |
| `user/test_trace.c` | Regression / demo program |
| `user/tracebench.c` | Optional timing demo |
| `Makefile` | `$U/_test_trace` and `$U/_tracebench` in `UPROGS`; `qemu-fs-unlock` before QEMU |

The stock MIT `README` (no extension) in this repo is unchanged; it still describes generic xv6 build/run.
