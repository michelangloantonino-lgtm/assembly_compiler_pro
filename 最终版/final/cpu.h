#ifndef CPU_H
#define CPU_H

#include "Segment.h"
#include "Hash.h"

typedef struct CPU {
    MemoryHandler *memory_handler;
    HashMap *context;
    HashMap *constant_pool;
} CPU;

CPU *cpu_init(int memory_size);
void cpu_destroy(CPU *cpu);
#endif
