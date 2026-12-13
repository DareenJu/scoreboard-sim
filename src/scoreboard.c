/* scoreboard.c - the scoreboard algorithm. */
#include <stdlib.h>
#include "scoreboard.h"

struct Simulator {
    const Config *cfg;
    MachineState *st;
    int cycle;
    /* TODO: FU status table, register result status, IQ, pc, halted flag, ... */
};

Simulator *sim_create(const Config *cfg, MachineState *st)
{
    Simulator *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->cfg = cfg;
    s->st = st;
    return s;
}

int sim_step(Simulator *sim)
{
    /* TODO: order of stages inside one cycle matters - decide and document it. */
    sim->cycle++;
    return 0;
}

void sim_destroy(Simulator *sim) { free(sim); }
