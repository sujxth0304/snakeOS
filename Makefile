# ==============================================================================
# SnakeOS — Build System
# ==============================================================================
# Cross-compiles C and NASM sources, links into an ELF kernel, and provides
# convenience targets for QEMU, GDB debugging, and testing.
#
# Targets:
#   make          - Build the kernel ELF
#   make run      - Build + launch in QEMU
#   make debug    - Build + launch in QEMU with GDB stub
#   make test     - Build + run automated tests
#   make clean    - Remove all build artifacts
# ==============================================================================

# --- Toolchain ---
CC      = i686-elf-gcc
AS      = nasm
LD      = i686-elf-gcc

# --- Flags ---
CFLAGS  = -std=c99 -ffreestanding -O2 -Wall -Wextra -Werror \
          -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
          -I include
ASFLAGS = -f elf32
LDFLAGS = -T linker.ld -ffreestanding -O2 -nostdlib -lgcc

# --- Source files ---
C_SRCS  = $(wildcard kernel/*.c) \
          $(wildcard kernel/arch/x86/*.c) \
          $(wildcard kernel/mm/*.c) \
          $(wildcard kernel/proc/*.c) \
          $(wildcard kernel/syscall/*.c) \
          $(wildcard drivers/*.c)

ASM_SRCS = $(wildcard boot/*.asm) \
           $(wildcard kernel/arch/x86/*.asm) \
           $(wildcard kernel/proc/*.asm)

# --- Object files (in build/ directory) ---
C_OBJS   = $(patsubst %.c, build/%.o, $(C_SRCS))
ASM_OBJS = $(patsubst %.asm, build/%.o, $(ASM_SRCS))
OBJS     = $(ASM_OBJS) $(C_OBJS)

# --- Output ---
KERNEL   = build/snakeos.elf

# ==============================================================================
# Targets
# ==============================================================================

.PHONY: all run debug test clean dirs

all: dirs $(KERNEL)

$(KERNEL): $(OBJS)
	@echo "[LINK] $@"
	@$(LD) $(LDFLAGS) -o $@ $^

# --- Compile C sources ---
build/%.o: %.c
	@mkdir -p $(dir $@)
	@echo "[CC]   $<"
	@$(CC) $(CFLAGS) -c $< -o $@

# --- Assemble NASM sources ---
build/%.o: %.asm
	@mkdir -p $(dir $@)
	@echo "[ASM]  $<"
	@$(AS) $(ASFLAGS) $< -o $@

# --- Create build directories ---
dirs:
	@mkdir -p build/boot
	@mkdir -p build/kernel/arch/x86
	@mkdir -p build/kernel/mm
	@mkdir -p build/kernel/proc
	@mkdir -p build/kernel/syscall
	@mkdir -p build/drivers

# --- QEMU targets ---
run: all
	@echo "[QEMU] Launching SnakeOS..."
	@qemu-system-i386 -kernel $(KERNEL) -m 128M

debug: all
	@echo "[QEMU] Launching with GDB stub on :1234..."
	@qemu-system-i386 -kernel $(KERNEL) -m 128M -s -S &
	@echo "Attach GDB with: gdb $(KERNEL) -ex 'target remote :1234'"

test: all
	@echo "[TEST] Running test suite..."
	@python3 tools/test.py

clean:
	@echo "[CLEAN] Removing build artifacts..."
	@rm -rf build/
