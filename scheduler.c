/* scheduler.c - Priority scheduler with time quantum */

#include "scheduler.h"
#include "process.h"

int currpid = -1;
static int time_quantum;
static int quantum_left;

/* initialize scheduler */
void sched_init(int quantum)
{
    time_quantum = quantum;
    quantum_left = quantum;
    currpid = -1;
}

/* pick READY process with highest priority */
static int pick_next(void)
{
    int best = -1;

    for (int i = 0; i < MAX_PROCS; i++) {
        if (proctab[i].state == PR_READY) {
            if (best < 0 || proctab[i].priority > proctab[best].priority)
                best = i;
        }
    }
    return best;
}

/* simulate CPU time usage */
void tick(void)
{
    if (currpid < 0)
        return;

    quantum_left--;

    /* preempt if higher-priority READY process exists */
    for (int i = 0; i < MAX_PROCS; i++) {
        if (proctab[i].state == PR_READY &&
            proctab[i].priority > proctab[currpid].priority) {
            schedule();
            return;
        }
    }

    if (quantum_left <= 0) {
        quantum_left = time_quantum;
        schedule();
    }
}

/* schedule next process */
void schedule(void)
{
    int next = pick_next();

    if (next < 0)
        return;

    /* only demote CURRENT → READY */
    if (currpid >= 0 &&
        proctab[currpid].state == PR_CURRENT) {
        proctab[currpid].state = PR_READY;
    }

    currpid = next;
    proctab[currpid].state = PR_CURRENT;

    proctab[currpid].entry();

    /* if process returns, terminate it */
    exit();
}