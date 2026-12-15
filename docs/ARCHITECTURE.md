# Architecture — xv6 System Call Tracing

## Scope

This document describes the course-project `trace(int mask)` extension on top of upstream MIT xv6 RISC-V. It does not claim authorship of xv6's original kernel or its system-call framework.

## Trace flow

```mermaid
flowchart TD
    A[User program calls trace mask] --> B[Generated user syscall stub]
    B --> C[Kernel syscall dispatch]
    C --> D[sys_trace sets current process trace_mask]
    E[User program issues another syscall] --> F[Kernel handler executes]
    F --> G{Mask selects syscall number?}
    G -- Yes --> H[Print PID and syscall name]
    G -- No --> I[No trace line]
    H --> J[Return to user program]
    I --> J
```

The actual dispatch logic is in `kernel/syscall.c`: it reads the syscall number from the process trapframe, calls the registered handler, then checks `trace_mask & (1U << num)`. It emits `pid <pid>: syscall <name>` when enabled.

## Per-process state and inheritance

- `kernel/proc.h` adds an integer mask to each `struct proc`.
- `allocproc()` clears the new process's mask.
- `kfork()` copies the parent's mask into its newly created child.
- `sys_trace()` reads a mask argument and updates the current process's mask.
- `trace(0)` clears the current process's mask and stops subsequent selected-call logging for that process.

## User-to-kernel interface

- `kernel/syscall.h` defines `SYS_trace` as syscall number 22.
- `user/user.h` declares `int trace(int);`.
- `user/usys.pl` generates the system-call stub.
- `kernel/syscall.c` registers the handler and includes a syscall-number-to-name table.

## Design boundaries

- The implementation traces selected **syscall names and process IDs**, not argument values or return values.
- Logging takes place **after** a syscall handler returns; non-returning handlers such as `exit()` do not pass through that logging statement.
- A child created by `fork()` inherits the parent's trace mask. The project does not establish guarantees about trace-mask behavior across every other process lifecycle transition.
- Trace output is emitted using the xv6 kernel console and thus affects performance measurements.
- The source is an educational extension, not Linux's `strace` implementation.

## Code map

| Layer | Files |
| --- | --- |
| Process state | `kernel/proc.h`, `kernel/proc.c` |
| Syscall definition and implementation | `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c` |
| User API | `user/user.h`, `user/usys.pl` |
| Validation programs | `user/test_trace.c`, `user/tracebench.c`, `scripts/verify_trace.py` |
| Build/run integration | `Makefile` |

See [`TEST_RESULTS.md`](TEST_RESULTS.md) for observed results, environment, and limitations.
