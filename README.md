# xv6-strace

CS380 Final Project — System Call Tracing Utility for xv6  
Team: Sapan Khadka, Swopnil Dahal, Nazha Hossain  
Southeast Missouri State University, Spring 2026

## What this does

This project adds a `trace(int mask)` system call to the xv6 RISC-V operating system.
A process sets a bitmask: bit `N` enables logging when syscall number `N` runs.
When a traced syscall runs, the kernel prints one line: `pid <pid>: syscall <name>`.
Child processes created with `fork()` inherit the parent's trace mask.

Example output:

```
pid 4: syscall write
pid 4: syscall fork
pid 5: syscall read
```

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
| `kernel/syscall.c` | `sys_trace` in table; `syscall_names[]`; after dispatch, if `(mask & (1 << num))` print `pid %d: syscall %s` |
| `kernel/sysproc.c` | `sys_trace()` — sets `myproc()->trace_mask` from argument |
| `user/user.h` | `int trace(int);` |
| `user/usys.pl` | `entry("trace")` |
| `user/test_trace.c` | Regression / demo program |
| `user/tracebench.c` | Optional timing demo |
| `Makefile` | `$U/_test_trace` and `$U/_tracebench` in `UPROGS` |

The stock MIT `README` (no extension) in this repo is unchanged; it still describes generic xv6 build/run.
