# RUET CSE 3202 — Lab Project Requirements Checklist

- **Institution**: Rajshahi University of Engineering & Technology (RUET), Department of CSE
- **Course**: CSE 3202 — Operating Systems Sessional (Session 2021–22)
- **Starter Repository**: [`farhan-shakib/kacchiOS`](https://github.com/farhan-shakib/kacchiOS)

This checklist maps the official course specification against what is implemented in this repository.

---

## Must Include (7 × 10 = 70%)

| # | Component | Requirement | Status | Files & Symbols | Notes |
| :-: | :--- | :--- | :---: | :--- | :--- |
| 1 | Memory Manager | Stack & Heap allocation | ✅ Done | [`memory.c`](../memory.c) — `meminit()`, `getmem()`, `getstk()` | 4-byte aligned first-fit allocator managing `[__kernel_end, 16 MB)` with block splitting |
| 2 | Process Manager | Process table | ✅ Done | [`process.h`](../process.h), [`process.c`](../process.c) — `pcb_t proctab[MAX_PROCS]` | Fixed 8-entry table initialized by `proc_init()` |
| 3 | Process Manager | Process creation | ✅ Done | [`process.c`](../process.c) — `create()` | Allocates PCB slot and stack via `getstk()`, sets priority, entry point, and `PR_READY` state |
| 4 | Process Manager | State transition | ✅ Done | [`process.h`](../process.h), [`process.c`](../process.c), [`scheduler.c`](../scheduler.c) | Supports `PR_TERMINATED` → `PR_READY` ↔ `PR_CURRENT` → `PR_TERMINATED` |
| 5 | Process Manager | Process termination | ✅ Done | [`process.c`](../process.c) — `kill()`, `exit()` | Marks process `PR_TERMINATED`, frees stack via `freestk()`, and reschedules on `exit()` |
| 6 | Scheduler | Clear scheduling policy | ✅ Done | [`scheduler.c`](../scheduler.c) — `pick_next()`, `tick()`, `schedule()` | Priority-based scheduling (highest priority `PR_READY` process runs first) with preemption check on `tick()` |
| 7 | Scheduler | Context switch | ⚠️ Partial | [`ctxsw.S`](../ctxsw.S), [`scheduler.h`](../scheduler.h), [`scheduler.c`](../scheduler.c) | `ctxsw(old_sp, new_sp)` x86 assembly routine is implemented and linked; `schedule()` currently invokes `entry()` directly rather than switching stacks via `ctxsw` |

---

## Good to Have (4 × 5 = 20%)

| # | Component | Requirement | Status | Files & Symbols | Notes |
| :-: | :--- | :--- | :---: | :--- | :--- |
| 1 | Memory Manager | Stack deallocation | ✅ Done | [`memory.c`](../memory.c) — `freestk()`, called in `kill()` & `exit()` | Returns process stack memory to `memlist` upon termination |
| 2 | Memory Manager | Heap deallocation | ✅ Done | [`memory.c`](../memory.c) — `freemem()` | 4-byte aligns size and prepends freed block back onto `memlist` |
| 3 | Process Manager | Utility functions for process-specific info | ⬜ Not Implemented | — | Could be added as `getpid()`, `getprio()`, `getstate()`, etc. |
| 4 | Scheduler | Configurable time quantum | ✅ Done | [`scheduler.c`](../scheduler.c), [`kernel.c`](../kernel.c) — `sched_init(5)` | `time_quantum` is passed to `sched_init()` and enforced in `tick()` |

---

## Bonus (4 × 2.5 = 10%)

| # | Component | Requirement | Status | Notes |
| :-: | :--- | :--- | :---: | :--- |
| 1 | Memory Manager | Optimized memory allocation | ⬜ Not Implemented | Free-block coalescing / sorted free list or best-fit policy |
| 2 | Process Manager | Add more states | ⬜ Not Implemented | E.g. `PR_SLEEP`, `PR_SUSP`, `PR_WAIT` |
| 3 | Process Manager | Inter-process communication (IPC) | ⬜ Not Implemented | E.g. XINU-style `send()` / `receive()` or shared message buffers |
| 4 | Scheduler | Implement Aging | ⬜ Not Implemented | Increment effective priority of waiting `PR_READY` processes to prevent starvation |
