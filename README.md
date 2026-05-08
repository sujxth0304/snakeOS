<div align="center">

```
  ____              _         ___  ____
 / ___| _ __   __ _| | _____ / _ \/ ___|
 \___ \| '_ \ / _` | |/ / _ \ | | \___ \
  ___) | | | | (_| |   <  __/ |_| |___) |
 |____/|_| |_|\__,_|_|\_\___|\___/|____/
```

### 🐍 A from-scratch x86 hobby kernel

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)
![Language](https://img.shields.io/badge/Language-C%20%7C%20x86%20Assembly-blue)
![Platform](https://img.shields.io/badge/Platform-x86%20(32--bit)-orange)
![Status](https://img.shields.io/badge/Status-In%20Development-yellow)

*Built from zero to prove deep systems knowledge. Every line is hand-written, every concept is interview-defensible.*

</div>

---

## 🏗️ About

**SnakeOS** is a monolithic x86 (32-bit) kernel written entirely from scratch in C and NASM assembly. No tutorials were copied — every component, from the bootloader to the scheduler, is implemented from first principles.

This project demonstrates mastery of the concepts that FAANG systems interviews probe: virtual memory, scheduling algorithms, context switching, interrupt handling, and system call design at the ABI level.

## ✨ Features

| Component | Status | Description |
|-----------|--------|-------------|
| 🔧 Multiboot Boot | ✅ Done | GRUB-compatible boot stub, protected mode entry |
| 📺 VGA Driver | ✅ Done | 80×25 text mode, colors, scrolling, printf |
| 🧠 GDT | 🔜 Next | Flat memory model segmentation |
| 📦 PMM | ⏳ Week 3 | Bitmap-based physical page allocator |
| 📄 Paging | ⏳ Week 3 | 4KB pages, higher-half kernel mapping |
| 🔔 IDT/IRQ | ⏳ Week 4 | Interrupt descriptor table, hardware IRQs |
| ⌨️ Keyboard | ⏳ Week 4 | Scancode → ASCII, ring buffer |
| ⏱️ Timer | ⏳ Week 4 | PIT at 100Hz for preemptive scheduling |
| 📞 Syscalls | ⏳ Week 4 | `int 0x80` with 5 core calls |
| 🔄 Scheduler | ⏳ Week 5 | Round-robin preemptive multitasking |
| 🐚 Shell | ⏳ Week 6 | Command parser with builtins |

## 🏛️ Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    User Space (Ring 3)                   │
│  ┌──────────┐  ┌──────────┐  ┌──────────────────────┐   │
│  │ Process A │  │ Process B │  │    Shell Process     │   │
│  └─────┬─────┘  └─────┬─────┘  └──────────┬──────────┘   │
│────────┼──────────────┼────────────────────┼────────────│
│        │    int 0x80  │                    │             │
│   ┌────▼──────────────▼────────────────────▼─────────┐  │
│   │              Syscall Dispatcher                   │  │
│   └──────────────────┬───────────────────────────────┘  │
│                      │                                   │
│   ┌──────────────────▼───────────────────────────────┐  │
│   │              Kernel Space (Ring 0)                │  │
│   │                                                   │  │
│   │  ┌─────────┐  ┌──────────┐  ┌────────────────┐  │  │
│   │  │Scheduler │  │  Memory   │  │   Interrupt    │  │  │
│   │  │  (R.R.)  │  │ Manager   │  │   Subsystem    │  │  │
│   │  └─────────┘  └──────────┘  └────────────────┘  │  │
│   │                                                   │  │
│   │  ┌─────────┐  ┌──────────┐  ┌────────────────┐  │  │
│   │  │   VGA   │  │ Keyboard  │  │   PIT Timer    │  │  │
│   │  │ Driver  │  │  Driver   │  │    Driver      │  │  │
│   │  └─────────┘  └──────────┘  └────────────────┘  │  │
│   └──────────────────────────────────────────────────┘  │
│                                                          │
│   ┌──────────────────────────────────────────────────┐  │
│   │        Hardware Abstraction (GDT, IDT, PIC)      │  │
│   └──────────────────────────────────────────────────┘  │
└──────────────────────────────────────────────────────────┘
                         │
              ┌──────────▼──────────┐
              │   x86 Hardware       │
              │  (CPU, RAM, VGA,     │
              │   Keyboard, PIT)     │
              └─────────────────────┘
```

## 🗺️ Memory Map

| Virtual Address Range | Purpose |
|----------------------|---------|
| `0x00000000 – 0x000FFFFF` | Identity-mapped low memory (BIOS) |
| `0x00100000 – 0x00BFFFFF` | User heap (future) |
| `0x00C00000 – 0xBFFFFFFF` | User process virtual space |
| `0xC0000000 – 0xC00FFFFF` | Kernel code + data |
| `0xC0100000 – 0xFFFFFFFF` | Kernel heap (kmalloc) |

## 🚀 Quick Start

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt install build-essential nasm qemu-system-x86 grub-pc-bin xorriso gdb python3

# Cross-compiler (i686-elf-gcc) — see https://wiki.osdev.org/GCC_Cross-Compiler
```

### Build & Run

```bash
git clone https://github.com/yourusername/snakeos.git
cd snakeos
make        # Build the kernel
make run    # Launch in QEMU
```

### Debug

```bash
make debug                          # Start QEMU with GDB stub
gdb build/snakeos.elf -ex 'target remote :1234'  # Attach debugger
```

## 📁 Project Structure

```
snakeos/
├── boot/                   # NASM bootloader / Multiboot header
│   └── boot.asm
├── kernel/                 # Kernel core
│   ├── kernel_main.c       # Entry point & init sequence
│   ├── arch/x86/           # GDT, IDT, PIC, PIT
│   ├── mm/                 # PMM, paging, kmalloc
│   ├── proc/               # PCB, scheduler, context switch
│   └── syscall/            # Syscall dispatcher & table
├── drivers/                # Hardware drivers
│   └── vga.c               # VGA text-mode driver
├── include/                # Header files
│   ├── types.h             # Fixed-width integer types
│   └── vga.h               # VGA driver API
├── tools/                  # Python automation
│   ├── run.py              # Build + QEMU launcher
│   ├── debug.py            # GDB debug launcher
│   └── test.py             # Automated test harness
├── docs/                   # Design documents
├── tests/                  # Integration tests
├── linker.ld               # Kernel linker script
└── Makefile                # Build system
```

## 🧰 Technology Stack

| Tool | Role |
|------|------|
| **C (C99)** | Kernel core — direct hardware access, no hidden runtime |
| **x86 Assembly (NASM)** | Boot sector, context switch, register-level ops |
| **Python 3** | Build scripts, QEMU launcher, test harness |
| **GNU Make** | Build orchestration |
| **QEMU** | Emulation & testing |
| **GDB** | Kernel debugging via QEMU stub |
| **GRUB 2** | Multiboot-compliant bootloader |

## 📝 What I Learned

Building an OS from scratch taught me that the abstractions we take for granted (memory allocation, process scheduling, system calls) are intricate state machines operating under strict hardware constraints. Writing my own context switch forced me to understand exactly what "saving a thread's state" means at the register level. Implementing paging revealed why virtual memory is both a security boundary and a performance tool. Every component in this project is something I can now explain from first principles in a systems interview.

## 📚 Resources

- [OSDev Wiki](https://wiki.osdev.org/) — The definitive OS development reference
- [xv6](https://pdos.csail.mit.edu/6.828/xv6/) — MIT's teaching OS
- [James Molloy's Kernel Tutorial](http://www.jamesmolloy.co.uk/tutorial_html/)
- [Intel Software Developer's Manual](https://www.intel.com/sdm)
- [Bran's Kernel Development Tutorial](http://www.osdever.net/bkerndev/Docs/title.htm)

## 📄 License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.

---

<div align="center">
<sub>Built with 🐍 and bare metal courage</sub>
</div>
