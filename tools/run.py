#!/usr/bin/env python3
"""
SnakeOS — QEMU Launcher

Builds the kernel and launches QEMU with sensible defaults.
Supports serial console output for debugging.

Usage:
    python3 tools/run.py          # Normal boot
    python3 tools/run.py --serial # Boot with serial output to terminal
"""

import subprocess
import sys
import os

# Paths
PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KERNEL_ELF = os.path.join(PROJECT_ROOT, "build", "snakeos.elf")

# QEMU configuration
QEMU_BIN = "qemu-system-i386"
QEMU_MEMORY = "128M"

def build():
    """Run make to build the kernel."""
    print("[*] Building SnakeOS...")
    result = subprocess.run(["make", "-C", PROJECT_ROOT, "all"], capture_output=True, text=True)
    if result.returncode != 0:
        print("[!] Build failed:")
        print(result.stderr)
        sys.exit(1)
    print("[+] Build successful.")

def run(serial=False):
    """Launch QEMU with the kernel."""
    if not os.path.isfile(KERNEL_ELF):
        print(f"[!] Kernel not found at {KERNEL_ELF}. Building first...")
        build()

    cmd = [
        QEMU_BIN,
        "-kernel", KERNEL_ELF,
        "-m", QEMU_MEMORY,
    ]

    if serial:
        cmd += ["-serial", "stdio"]

    print(f"[*] Launching: {' '.join(cmd)}")
    try:
        subprocess.run(cmd)
    except FileNotFoundError:
        print(f"[!] {QEMU_BIN} not found. Install QEMU:")
        print("    sudo apt install qemu-system-x86")
        sys.exit(1)

if __name__ == "__main__":
    serial = "--serial" in sys.argv
    build()
    run(serial=serial)
