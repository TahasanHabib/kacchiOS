# 🍚 kacchiOS

An extended educational 32-bit x86 bare-metal operating system built on top of the [kacchiOS starter kernel](https://github.com/farhan-shakib/kacchiOS) for **CSE 3202 (Operating Systems Sessional)** at the Department of Computer Science & Engineering, **Rajshahi University of Engineering & Technology (RUET)** (Session 2021–22).

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Architecture](https://img.shields.io/badge/Arch-x86%20(i386)-lightgrey.svg)]()
[![Emulator](https://img.shields.io/badge/Emulator-QEMU-orange.svg)]()
[![Language](https://img.shields.io/badge/Language-C%20%26%20x86%20Assembly-informational.svg)]()

---

## 📖 Overview

The starter `kacchiOS` repository provides a minimal Multiboot-compliant kernel that boots under QEMU, initializes COM1 serial I/O, and runs a single echo loop (the null process).

This project extends `kacchiOS` with the three core OS subsystems required by the course lab specification (inspired by **XINU OS**):

1. **Memory Manager** (`memory.c`, `memory.h`) — Dynamic heap and per-process stack allocation & deallocation over a linked free-block list starting at `__kernel_end` up to 16 MB.
2. **Process Manager** (`process.c`, `process.h`) — Fixed-size process table (`proctab`), Process Control Blocks (`pcb_t`), process creation, state transitions (`PR_CURRENT`, `PR_READY`, `PR_TERMINATED`), and termination (`kill`, `exit`).
3. **Priority Scheduler & Context Switch** (`scheduler.c`, `scheduler.h`, `ctxsw.S`) — Priority-based process scheduling with a configurable time quantum (`sched_init`), tick-based preemption (`tick`), and an x86 assembly stack-switching routine (`ctxsw`).

---

## ✅ Course Requirements & Checklist

The lab assignment (*RUET CSE 3202 — Operating Systems Sessional*) evaluates three components across **Must Include (70%)**, **Good to Have (20%)**, and **Bonus (10%)** tiers:

| Component | Category | Requirement | Status | Implementation |
| :--- | :--- | :--- | :---: | :--- |
| **Memory Manager** | Must Include | Stack & Heap allocation | ✅ | `getmem()`, `getstk()` in [`memory.c`](memory.c) |
| | Good to Have | Stack & Heap deallocation | ✅ | `freemem()`, `freestk()` in [`memory.c`](memory.c) |
| | Bonus | Optimized memory allocation (coalescing / best-fit) | ⬜ | Planned enhancement |
| **Process Manager** | Must Include | Process table | ✅ | `proctab[MAX_PROCS]` (`MAX_PROCS = 8`) in [`process.c`](process.c) |
| | Must Include | Process creation | ✅ | `create()` in [`process.c`](process.c) |
| | Must Include | State transition | ✅ | `PR_READY` ↔ `PR_CURRENT` → `PR_TERMINATED` in [`process.c`](process.c) & [`scheduler.c`](scheduler.c) |
| | Must Include | Process termination | ✅ | `kill()`, `exit()` in [`process.c`](process.c) |
| | Good to Have | Utility functions to get process-specific info | ⬜ | Planned enhancement |
| | Bonus | Additional process states / IPC | ⬜ | Planned enhancement |
| **Scheduler** | Must Include | Clear scheduling policy | ✅ | Highest-priority-first (`pick_next()`) in [`scheduler.c`](scheduler.c) |
| | Must Include | Context switch | ⚠️ | `ctxsw` assembly routine in [`ctxsw.S`](ctxsw.S) (linked into kernel; see [Architecture Notes](docs/ARCHITECTURE.md#4-scheduler--context-switch)) |
| | Good to Have | Configurable time quantum | ✅ | `sched_init(int quantum)` & `tick()` in [`scheduler.c`](scheduler.c) |
| | Bonus | Aging (starvation prevention) | ⬜ | Planned enhancement |

For a detailed item-by-item breakdown, see [`docs/REQUIREMENTS_CHECKLIST.md`](docs/REQUIREMENTS_CHECKLIST.md).

---

## 🏗️ Architecture

```mermaid
flowchart TD
    Boot["boot.S (Multiboot Entry)"] --> KMain["kmain() in kernel.c"]
    KMain --> Serial["serial_init() — COM1 0x3F8"]
    KMain --> Mem["meminit() — Free List [__kernel_end .. 16 MB]"]
    KMain --> Proc["proc_init() — proctab[8]"]
    KMain --> Sched["sched_init(5) — Quantum = 5"]
    Sched --> NullCreate["create(null_proc, 1024, priority=0)"]
    NullCreate --> Dispatch["schedule()"]
    Dispatch --> Shell["null_proc() — Interactive kacchiOS> Shell"]
    Shell -- "create(A)" --> ProcA["processA (priority=10)"]
    Shell -- "create(B)" --> ProcB["processB (priority=5)"]
    ProcA -- "tick() / exit()" --> Dispatch
    ProcB -- "tick() / exit()" --> Dispatch
```

### Key Subsystems

- **Memory Layout (`link.ld` & `memory.c`)**: The kernel is loaded at `1 MB` (`0x00100000`). The linker exports a 4 KB-aligned `__kernel_end` symbol, and `meminit()` turns `[__kernel_end, 0x01000000)` into a single free block managed via a 4-byte-aligned first-fit singly-linked list (`struct memblk`).
- **Process Table (`process.h` & `process.c`)**: Supports up to `MAX_PROCS = 8` concurrent entries. Each PCB stores `pid`, `state`, `priority`, `stack_base`, `stack_size`, `stack_ptr`, and `entry`.
- **Scheduler (`scheduler.c` & `ctxsw.S`)**: Uses priority scheduling where higher integer values mean higher priority (`null_proc = 0`, `processB = 5`, `processA = 10`). On each `tick()`, the scheduler checks for higher-priority ready processes and decrements `quantum_left` before triggering `schedule()`.

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for full data structures, memory diagrams, state transitions, and API documentation.

---

## 📁 Project Structure

```text
kacchiOS/
├── boot.S                        # Multiboot header, 16 KB boot stack, BSS clear, jump to kmain
├── link.ld                       # ELF32 i386 linker script (1 MB load address, exports __kernel_end)
├── kernel.c                      # Kernel init, null_proc shell, demo processes (processA, processB)
├── memory.h / memory.c           # Heap & stack memory manager (meminit, getmem, freemem, getstk, freestk)
├── process.h / process.c         # PCB, process table, lifecycle (proc_init, create, kill, exit)
├── scheduler.h / scheduler.c     # Priority scheduler & configurable time quantum (sched_init, tick, schedule)
├── ctxsw.S                       # x86 assembly stack-pointer context switch routine
├── serial.h / serial.c           # COM1 (0x3F8) serial port driver
├── string.h / string.c           # Freestanding strlen, strcmp, strcpy
├── io.h                          # Inline x86 inb / outb port I/O wrappers
├── types.h                       # Freestanding fixed-width integer types and NULL
├── Makefile                      # Cross-compilation & QEMU run/debug targets
├── LICENSE                       # MIT License
├── README.md                     # Project overview and usage guide
└── docs/
    ├── ARCHITECTURE.md           # Subsystem design, memory map, state machine & API reference
    └── REQUIREMENTS_CHECKLIST.md # Detailed mapping against RUET CSE 3202 lab rubric
```

---

## 🚀 Getting Started

### Prerequisites

You need a 32-bit x86 cross-compiler (or multilib GCC on x86_64 Linux) and QEMU (`qemu-system-i386`):

```bash
# Ubuntu / Debian (ARM64 host — matches current Makefile defaults)
sudo apt-get install gcc-i686-linux-gnu binutils-i686-linux-gnu qemu-system-x86 make

# Ubuntu / Debian (x86_64 host)
sudo apt-get install build-essential gcc-multilib qemu-system-x86

# macOS (Homebrew)
brew install i686-elf-gcc qemu
```

### Build and Run

```bash
# Clone the repository
git clone https://github.com/TahasanHabib/kacchiOS.git
cd kacchiOS

# Build with the default i686-linux-gnu cross-toolchain
make clean && make

# Run in QEMU (serial console in terminal)
make run
```

#### Overriding the Toolchain on Other Platforms

The [`Makefile`](Makefile) defaults to `i686-linux-gnu-{gcc,ld,as}` (configured for ARM64 Linux hosts). You can override the variables on the command line without editing the file:

```bash
# On macOS with Homebrew i686-elf-gcc
make CC=i686-elf-gcc LD=i686-elf-ld AS=i686-elf-as

# On x86_64 Linux with native gcc-multilib
make CC=gcc LD=ld AS=as CFLAGS="-m32 -ffreestanding -O2 -Wall -Wextra -nostdinc -fno-builtin -fno-stack-protector -I." ASFLAGS="--32"
```

### Makefile Targets

| Target | Description |
| :--- | :--- |
| `make` / `make all` | Compile C/assembly sources and link `kernel.elf` |
| `make run` | Boot `kernel.elf` in QEMU (64 MB RAM, headless serial stdio) |
| `make run-vga` | Boot `kernel.elf` in QEMU with VGA window + serial monitor |
| `make debug` | Launch QEMU paused (`-s -S`) waiting for GDB on `localhost:1234` |
| `make clean` | Remove object files (`*.o`) and `kernel.elf` |

*(To exit QEMU in `-serial stdio -display none` mode, press `Ctrl+A` then `X`.)*

---

## 💻 Interactive Shell Usage

Once booted, `null_proc` starts an interactive serial prompt supporting these commands:

| Command | Behavior |
| :--- | :--- |
| `create(A)` | Spawns `processA` (1024-byte stack, priority `10`), prints `"HI A"` 5 times calling `tick()` each iteration, then exits and frees its stack |
| `create(B)` | Spawns `processB` (1024-byte stack, priority `5`), prints `"HI B"` 5 times calling `tick()` each iteration, then exits and frees its stack |

### Sample Session

```text
========================================
    kacchiOS - Minimal Baremetal OS
========================================
Hello from kacchiOS!
Kernel start
Memory initialized
Running null process...

kacchiOS> create(A)
Process A created
HI A
HI A
HI A
HI A
HI A
kacchiOS> create(B)
Process B created
HI B
HI B
HI B
HI B
HI B
kacchiOS>
```

---

## 🔮 Known Limitations & Future Work

This repository preserves the completed OS lab project as built for the course. Natural next extensions include:

- **Full Register-Preserving Context Switch**: Initialize per-process stack frames inside `create()` and wire `schedule()` to call `ctxsw(&old_sp, new_sp)` (saving callee-saved registers `ebx`, `esi`, `edi`, `ebp`, `eflags`) so processes resume cleanly mid-execution rather than re-entering `entry()`.
- **Memory Coalescing**: Keep `memlist` sorted by address and merge adjacent free blocks in `freemem()` to eliminate external fragmentation.
- **Hardware Timer Interrupts (PIT / IDT)**: Drive `tick()` via IRQ0 instead of cooperative calls inside processes.
- **Process Utilities, Extra States & IPC**: Add getters (`getpid`, `getprio`, `ps`), sleeping/blocked states, priority aging, and message passing.

---

## 🙏 Acknowledgments

- **Base Starter OS**: Built on [`farhan-shakib/kacchiOS`](https://github.com/farhan-shakib/kacchiOS) by **Md Farhan Shakib** (Department of CSE, RUET).
- **Course**: CSE 3202 — Operating Systems Sessional, RUET (Session 2021–22).
- **References**: *Operating System Design: The Xinu Approach* (Douglas Comer) and the [OSDev Wiki](https://wiki.osdev.org/).

## 📄 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.
