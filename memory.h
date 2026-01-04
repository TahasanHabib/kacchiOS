#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

void meminit(void);
void* getmem(uint32_t size);
void freemem(void *ptr, uint32_t size);

void* getstk(uint32_t size);
void freestk(void *ptr, uint32_t size);

#endif