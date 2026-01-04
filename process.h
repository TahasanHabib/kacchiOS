/* process.h - Process management definitions */

#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"

/* maximum number of processes */
#define MAX_PROCS 8

/* process states */
typedef enum {
    PR_CURRENT,
    PR_READY,
    PR_TERMINATED
} proc_state_t;

/* Process Control Block (PCB) */
typedef struct pcb {
    int pid;
    proc_state_t state;

    int priority;              /* higher value = higher priority */

    void *stack_base;
    uint32_t stack_size;
    void *stack_ptr;

    void (*entry)(void);
} pcb_t;

/* global process table (quick & sloppy by design) */
extern pcb_t proctab[MAX_PROCS];

/* process manager functions */
void proc_init(void);
int create(void (*entry)(void), uint32_t stack_size, int priority);
void kill(int pid);
void exit(void);

#endif