/* scoreboard.h - scoreboard pipeline: Fetch/IQ, Issue, Read Operands, Execute, Write Result. */
#ifndef SCOREBOARD_H
#define SCOREBOARD_H
#include "config.h"
#include "memory.h"

#define IQ_SIZE 16

/* TODO: design together - functional unit status (Busy, Op, Fi, Fj, Fk, Qj, Qk, Rj, Rk),
 * register result status, instruction queue, per-instruction timing record for traceinst. */

typedef struct Simulator Simulator;

Simulator *sim_create(const Config *cfg, MachineState *st);
/* Advance one clock cycle. Returns 0 when HALT has been reached and everything has drained. */
int  sim_step(Simulator *sim);
void sim_destroy(Simulator *sim);

#endif
