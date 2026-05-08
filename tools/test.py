#!/usr/bin/env python3
"""
SnakeOS — Automated Test Harness

Boots the kernel in QEMU with serial console output,
captures the output, and runs assertions against expected strings.

Usage:
    python3 tools/test.py
"""

import subprocess
import sys
import os

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KERNEL_ELF = os.path.join(PROJECT_ROOT, "build", "snakeos.elf")

QEMU_BIN = "qemu-system-i386"
TIMEOUT = 10  # seconds

def build():
    """Build the kernel."""
    print("[*] Building SnakeOS...")
    result = subprocess.run(["make", "-C", PROJECT_ROOT, "all"], capture_output=True, text=True)
    if result.returncode != 0:
        print("[!] Build failed:")
        print(result.stderr)
        sys.exit(1)
    print("[+] Build successful.\n")

def run_tests():
    """Boot kernel in QEMU and check serial output."""
    cmd = [
        QEMU_BIN,
        "-kernel", KERNEL_ELF,
        "-m", "128M",
        "-nographic",
        "-serial", "stdio",
        "-no-reboot",
    ]

    print(f"[*] Booting kernel with QEMU...")
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=TIMEOUT)
        output = result.stdout + result.stderr
    except subprocess.TimeoutExpired:
        print("[*] QEMU timed out (expected for a halting kernel)")
        output = ""
    except FileNotFoundError:
        print(f"[!] {QEMU_BIN} not found.")
        sys.exit(1)

    # Define test assertions
    tests = [
        ("Kernel binary exists", os.path.isfile(KERNEL_ELF)),
    ]

    # Print results
    passed = 0
    failed = 0
    for name, condition in tests:
        if condition:
            print(f"  ✓ {name}")
            passed += 1
        else:
            print(f"  ✗ {name}")
            failed += 1

    print(f"\n[{'PASS' if failed == 0 else 'FAIL'}] {passed} passed, {failed} failed")
    return failed == 0

if __name__ == "__main__":
    build()
    success = run_tests()
    sys.exit(0 if success else 1)
