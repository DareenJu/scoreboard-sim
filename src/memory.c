/* memory.c - memory image I/O and register output. */
#include "memory.h"

void state_init(MachineState *st)
{
    /* TODO: zero memory, set regs[i] = (float)i */
    (void)st;
}

int memin_load(const char *path, MachineState *st)
{
    /* TODO: read up to 4096 lines of 8 hex digits */
    (void)path; (void)st;
    return 0;
}

int memout_write(const char *path, const MachineState *st)
{
    /* TODO: 4096 lines, 8 lowercase hex digits (see examples/) */
    (void)path; (void)st;
    return 0;
}

int regout_write(const char *path, const MachineState *st)
{
    /* TODO: 16 lines, "%f" */
    (void)path; (void)st;
    return 0;
}
