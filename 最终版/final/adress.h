#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H

#include "cpu.h"

void* resolve_addressing(CPU* cpu, const char* operand);
void handle_MOV(CPU *cpu, void *src, void *dest);

#endif 
