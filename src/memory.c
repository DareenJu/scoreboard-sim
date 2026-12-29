/* memory.c - memory image I/O and register output. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "memory.h"

/* Moves past a UTF-8 byte order mark (EF BB BF) if there is one, otherwise back to the start. */
void skip_bom(FILE *f)
{
    if (fgetc(f) != 0xEF || fgetc(f) != 0xBB || fgetc(f) != 0xBF) rewind(f);
}

/* Clears the memory and sets the initial register values F[i] = i. */
void state_init(MachineState *st)
{
    memset(st->mem, 0, sizeof st->mem);
    for (int i = 0; i < NUM_REGS; i++) st->regs[i] = (float)i;
}

/* Loads memin.txt (one 8-digit hex word per line, starting at address 0). Words missing at the
 * end of the file stay 0. Returns 0, or -1 if the file cannot be read. */
int memin_load(const char *path, MachineState *st)
{
    FILE *f = fopen(path, "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", path); return -1; }
    skip_bom(f);
    char line[128];
    int n = 0;
    while (n < MEM_SIZE && fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) continue;                        /* skip blank lines */
        st->mem[n++] = (uint32_t)strtoul(p, NULL, 16);
    }
    fclose(f);
    return 0;
}

/* Writes the final memory image in the memin.txt format. Returns 0, or -1 on error. */
int memout_write(const char *path, const MachineState *st)
{
    FILE *f = fopen(path, "w");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return -1; }
    /* The course example stops after the last non-zero word (the tail is all zeros). */
    int last = MEM_SIZE - 1;
    while (last >= 0 && st->mem[last] == 0) last--;
    for (int i = 0; i <= last; i++) fprintf(f, "%08x\n", (unsigned)st->mem[i]);
    fclose(f);
    return 0;
}

/* Writes the 16 registers as decimal numbers, F0 first. Returns 0, or -1 on error. */
int regout_write(const char *path, const MachineState *st)
{
    FILE *f = fopen(path, "w");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return -1; }
    for (int i = 0; i < NUM_REGS; i++) fprintf(f, "%f\n", (double)st->regs[i]);
    fclose(f);
    return 0;
}
