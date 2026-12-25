/* memory.h - main memory (4096 x 32-bit words) and FP register file. */
#ifndef MEMORY_H
#define MEMORY_H
#include <stdint.h>

#define MEM_SIZE 4096
#define NUM_REGS 16

typedef struct {
    uint32_t mem[MEM_SIZE];
    float    regs[NUM_REGS];  /* single precision; F[i] = i at start */
} MachineState;

void state_init(MachineState *st);
int  memin_load(const char *path, MachineState *st);     /* missing tail lines = 0 */
int  memout_write(const char *path, const MachineState *st);   /* up to the last non-zero word */
int  regout_write(const char *path, const MachineState *st);

#endif
