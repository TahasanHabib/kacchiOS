# kacchiOS Architecture & Design Reference

This document describes the internal architecture, memory layout, data structures, and execution flow of the extended **kacchiOS** kernel.

---

## 1. Boot Sequence & Memory Map

### Bootloader Entry (`boot.S`)

`kacchiOS` uses a Multiboot v1 header (`magic = 0x1BADB002`, `flags = 0x00000000`) so QEMU (`-kernel kernel.elf`) or GRUB can load the kernel directly into 32-bit protected mode:

1. Disables hardware interrupts (`cli`).
2. Sets `%esp` to `stack_top` (a 16 KB boot stack reserved in `.bss`).
3. Zero-initializes the `.bss` section from `__bss_start` to `__bss_end` using `rep stosb`.
4. Calls `kmain()` in [`kernel.c`](../kernel.c).
5. If `kmain()` ever returns, enters an infinite `cli; hlt` loop.

### Physical Memory Map (`link.ld` & `memory.c`)

```text
0x00000000 ┌───────────────────────────────────────┐
           │ Low Memory / BIOS / Real-Mode IVT     │
0x00100000 ├───────────────────────────────────────┤  ← Kernel load address (1 MB)
           │ .text (.multiboot, .text*, .rodata*)  │
           │ .data                                 │
           │ .bss  (16 KB boot stack + globals)    │
           │ (4 KB page alignment padding)         │
__kernel_end ├─────────────────────────────────────┤  ← minheap
           │                                       │
           │ Dynamic Heap & Process Stacks         │
           │ Managed by memlist (struct memblk)    │
           │                                       │
0x01000000 └───────────────────────────────────────┘  ← maxheap (16 MB limit)
```

---

## 2. Memory Manager (`memory.h`, `memory.c`)

Inspired by XINU's memory management interface, the memory manager provides dynamic allocation and deallocation for both heap memory and per-process stacks from the same free pool `[__kernel_end, 0x01000000)`.

### Data Structure

```c
struct memblk {
    uint32_t size;          /* size of this free block in bytes */
    struct memblk *next;    /* pointer to next free block */
};
```

- `minheap = &__kernel_end`
- `maxheap = (uint8_t *)0x01000000` (16 MB ceiling)
- `memlist`: head pointer of the singly-linked free block list.

### API Reference

| Function | Signature | Behavior |
| :--- | :--- | :--- |
| `meminit` | `void meminit(void)` | Initializes `memlist` as one contiguous free block of size `maxheap - minheap` and logs `"Memory initialized\n"`. |
| `getmem` | `void* getmem(uint32_t size)` | Rounds `size` up to a 4-byte boundary. Traverses `memlist` using **first-fit**. Splits the block if `curr->size > size + sizeof(struct memblk)`; otherwise unlinks the entire block. Returns `NULL` and prints `"getmem: out of memory\n"` if no block fits. |
| `freemem` | `void freemem(void *ptr, uint32_t size)` | Aligns `size` to 4 bytes, writes a `struct memblk` header at `ptr`, and prepends the block to `memlist`. |
| `getstk` | `void* getstk(uint32_t size)` | 4-byte aligns `size` and delegates to `getmem(size)` to allocate a process stack. |
| `freestk` | `void freestk(void *ptr, uint32_t size)` | Delegates to `freemem(ptr, size)` to reclaim a terminated process's stack. |

### Design Trade-offs

- **Pros**: Zero external dependencies, O(1) deallocation, simple XINU-style fixed-overhead free list headers embedded directly inside free regions.
- **Limitation**: `freemem()` prepends freed blocks without address-order insertion or adjacent-block coalescing, so heavy allocate/free workloads can accumulate external fragmentation.

---

## 3. Process Manager (`process.h`, `process.c`)

### Process States

```mermaid
stateDiagram-v2
    [*] --> PR_TERMINATED : proc_init()
    PR_TERMINATED --> PR_READY : create()
    PR_READY --> PR_CURRENT : schedule()
    PR_CURRENT --> PR_READY : preempted / quantum expired
    PR_CURRENT --> PR_TERMINATED : exit() / kill()
    PR_READY --> PR_TERMINATED : kill()
```

### Process Control Block (`pcb_t`)

```c
#define MAX_PROCS 8

typedef enum {
    PR_CURRENT,
    PR_READY,
    PR_TERMINATED
} proc_state_t;

typedef struct pcb {
    int pid;                   /* slot index / process ID (0..MAX_PROCS-1) */
    proc_state_t state;        /* PR_CURRENT, PR_READY, or PR_TERMINATED */
    int priority;              /* higher integer = higher priority */
    void *stack_base;          /* base address returned by getstk() */
    uint32_t stack_size;       /* allocated stack size in bytes */
    void *stack_ptr;           /* top-of-stack pointer (stack_base + stack_size) */
    void (*entry)(void);       /* process entry function */
} pcb_t;
```

All PCBs reside in the global static table `pcb_t proctab[MAX_PROCS]`.

### API Reference

| Function | Signature | Behavior |
| :--- | :--- | :--- |
| `proc_init` | `void proc_init(void)` | Marks all `MAX_PROCS` slots `PR_TERMINATED` and clears all fields. |
| `create` | `int create(void (*entry)(void), uint32_t stack_size, int priority)` | Finds the first `PR_TERMINATED` slot, allocates a stack via `getstk(stack_size)`, initializes PCB fields with `state = PR_READY` and `stack_ptr = (uint8_t *)stack + stack_size`, and returns `pid` (or `-1` if table is full or OOM). |
| `kill` | `void kill(int pid)` | Validates `pid`, frees its stack with `freestk()`, resets all PCB fields, and sets state to `PR_TERMINATED`. |
| `exit` | `void exit(void)` | Marks `proctab[currpid]` as `PR_TERMINATED`, frees its stack via `freestk()`, sets `currpid = -1`, and invokes `schedule()` to dispatch the next ready process. |

---

## 4. Scheduler & Context Switch (`scheduler.h`, `scheduler.c`, `ctxsw.S`)

### Scheduling Policy

The scheduler implements **priority-based scheduling with a configurable time quantum**:

- `currpid`: global ID of the currently executing process (`-1` when idle).
- `time_quantum` / `quantum_left`: configured via `sched_init(int quantum)` (set to `5` in `kmain()`).
- `pick_next()`: linearly scans `proctab[0..MAX_PROCS-1]` and selects the `PR_READY` process with the highest `priority`.

### Tick & Preemption (`tick()`)

Processes cooperatively call `tick()` to report CPU progress:

1. Decrements `quantum_left`.
2. Scans `proctab` for any `PR_READY` process with `priority > proctab[currpid].priority`. If found, immediately calls `schedule()`.
3. Otherwise, if `quantum_left <= 0`, resets `quantum_left = time_quantum` and calls `schedule()`.

### Dispatch & Context Switch (`schedule()` and `ctxsw.S`)

In `schedule()`:
1. Calls `pick_next()` to find the highest-priority `PR_READY` process.
2. If the current process is still `PR_CURRENT`, demotes it to `PR_READY`.
3. Updates `currpid = next` and sets `proctab[currpid].state = PR_CURRENT`.
4. Invokes `proctab[currpid].entry()`, followed by `exit()` if the function returns.

The project also includes [`ctxsw.S`](../ctxsw.S) (declared in [`scheduler.h`](../scheduler.h) and linked into `kernel.elf`):

```asm
.global ctxsw

ctxsw:
    # save current stack pointer
    movl 4(%esp), %eax
    movl %esp, (%eax)

    # load new stack pointer
    movl 8(%esp), %esp

    ret
```

> **Implementation Note**: In the current version of `kacchiOS`, `ctxsw` is assembled and linked into `kernel.elf`, while `schedule()` directly invokes `proctab[currpid].entry()`. Because `processA` (priority 10) and `processB` (priority 5) run to completion before `null_proc` (priority 0) resumes, direct invocation works for the demo commands; wiring `schedule()` to switch stacks through `ctxsw(&proctab[old].stack_ptr, proctab[next].stack_ptr)` with saved callee registers (`ebx`, `esi`, `edi`, `ebp`) and an initial return frame in `create()` is the clean path to full preemptive resumption.

---

## 5. Serial Driver & Kernel Shell (`serial.c`, `kernel.c`)

- **COM1 (`0x3F8`)**: Configured at 38400 baud, 8N1, FIFO enabled (`0xC7`). `serial_putc()` translates `\n` to `\r\n` and polls LSR bit 5 (`0x20`). `serial_getc()` polls LSR bit 0 (`0x01`).
- **Null Process (`null_proc`)**: Created at priority `0` with a 1024-byte stack. Loops reading up to 127 characters from COM1 (with backspace handling `\b` / `0x7F`), dispatches `create(A)` and `create(B)` via `createcmd()`, and calls `tick()` so any higher-priority process created by the command runs immediately.
