#!/usr/bin/env python3
"""
SnakeOS — GDB Debug Launcher

Launches QEMU in debug mode (paused, with GDB stub on port 1234)
and optionally opens GDB with the kernel symbols loaded.

Usage:
    python3 tools/debug.py          # Launch QEMU in debug mode
    python3 tools/debug.py --gdb    # Also open GDB connected to QEMU
"""

import subprocess
import sys
import os
import time

# Paths
PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KERNEL_ELF = os.path.join(PROJECT_ROOT, "build", "snakeos.elf")

QEMU_BIN = "qemu-system-i386"
QEMU_MEMORY = "128M"
GDB_PORT = 1234

def build():
    """Build the kernel."""
    print("[*] Building SnakeOS...")
    result = subprocess.run(["make", "-C", PROJECT_ROOT, "all"], capture_output=True, text=True)
    if result.returncode != 0:
        print("[!] Build failed:")
        print(result.stderr)
        sys.exit(1)
    print("[+] Build successful.")

def launch_qemu():
    """Launch QEMU paused with GDB stub."""
    cmd = [
        QEMU_BIN,
        "-kernel", KERNEL_ELF,
        "-m", QEMU_MEMORY,
        "-s",               # GDB stub on port 1234
        "-S",               # Start paused
        "-serial", "stdio",
    ]
    print(f"[*] QEMU debug mode: {' '.join(cmd)}")
    print(f"[*] Attach GDB with: target remote :{GDB_PORT}")
    return subprocess.Popen(cmd)

def launch_gdb():
    """Launch GDB and connect to QEMU."""
    cmd = [
        "gdb", KERNEL_ELF,
        "-ex", f"target remote :{GDB_PORT}",
        "-ex", "break kernel_main",
        "-ex", "continue",
    ]
    print(f"[*] GDB: {' '.join(cmd)}")
    subprocess.run(cmd)

if __name__ == "__main__":
    build()
    qemu_proc = launch_qemu()

    if "--gdb" in sys.argv:
        time.sleep(1)  # Wait for QEMU to start
        launch_gdb()
        qemu_proc.terminate()
    else:
        print(f"\n[*] QEMU is paused. Connect GDB to port {GDB_PORT}.")
        print("[*] Press Ctrl+C to stop.")
        try:
            qemu_proc.wait()
        except KeyboardInterrupt:
            qemu_proc.terminate()
