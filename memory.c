#include "types.h"
#include "serial.h"

/* linker */
extern uint8_t __kernel_end;

// heap boundaries
static uint8_t *minheap;   /* start of free memory */
static uint8_t *maxheap;   /* end of free memory */
/* memory block structure */
struct memblk {
    uint32_t size;          /* size of this free block */
    struct memblk *next;    /* next free block */
};

/* head of free memory list */
static struct memblk *memlist;


void meminit(void)
{
    minheap = &__kernel_end;
    maxheap = (uint8_t *)0x01000000;   /* 16 MB RAM limit */

    /* initialize one big free block */
    memlist = (struct memblk *)minheap;
    memlist->size = (uint32_t)(maxheap - minheap);
    memlist->next = NULL;

    serial_puts("Memory initialized\n");
}


void* getmem(uint32_t size)
{
    struct memblk *prev = NULL;
    struct memblk *curr = memlist;

    /* align size to 4 bytes */
    if (size % 4 != 0)
        size += (4 - (size % 4));

    while (curr != NULL) {

        if (curr->size >= size) {
            void *addr = (void *)curr;

            /* split block if large enough */
            if (curr->size > size + sizeof(struct memblk)) {
                struct memblk *next =
                    (struct memblk *)((uint8_t *)curr + size);

                next->size = curr->size - size;
                next->next = curr->next;

                if (prev)
                    prev->next = next;
                else
                    memlist = next;
            } else {
                /* use entire block */
                if (prev)
                    prev->next = curr->next;
                else
                    memlist = curr->next;
            }

            return addr;
        }

        prev = curr;
        curr = curr->next;
    }

    serial_puts("getmem: out of memory\n");
    return NULL;
}


void freemem(void *ptr, uint32_t size)
{
    struct memblk *block = (struct memblk *)ptr;

    /* align size */
    if (size % 4 != 0)
        size += (4 - (size % 4));

    block->size = size;
    block->next = memlist;
    memlist = block;
}


void* getstk(uint32_t size)
{
    /* stacks must be aligned */
    if (size % 4 != 0)
        size += (4 - (size % 4));

    return getmem(size);
}

// free stack memory
void freestk(void *ptr, uint32_t size)
{
    freemem(ptr, size);
}