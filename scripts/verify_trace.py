"""Verify system call tracing from a captured QEMU session."""

import re
import sys
from pathlib import Path


def main():
    if len(sys.argv) != 2:
        print("Usage: python3 scripts/verify_trace.py <runtime-log>")
        return 1

    log = Path(sys.argv[1]).read_text()

    expected = ["write", "fork", "read"] + ["getpid"] * 10
    actual = re.findall(r"pid \d+: syscall (\w+)", log)

    checks = {
        "Functional test completed":
            "test_trace: all functional checks passed" in log,
        "Benchmark completed":
            "tracebench: completed" in log,
        "Exact system call sequence":
            actual == expected,
    }

    for name, passed in checks.items():
        print(f"{'PASS' if passed else 'FAIL'}: {name}")

    if not all(checks.values()):
        print("Expected:", expected)
        print("Actual:", actual)
        return 1

    print("ALL TRACE OUTPUT CHECKS PASSED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
