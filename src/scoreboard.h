/* scoreboard.h - scoreboard pipeline: Fetch/IQ, Issue, Read Operands, Execute, Write Result. */
#ifndef SCOREBOARD_H
#define SCOREBOARD_H
#include "config.h"
#include "memory.h"
#include "trace.h"

#define IQ_SIZE 16

typedef struct Simulator Simulator;

Simulator *sim_create(const Config *cfg, MachineState *st);
/* Advance one clock cycle. Returns 0 when HALT has been reached and everything has drained
 * (or on a fatal error such as an instruction whose unit type has 0 units). */
int  sim_step(Simulator *sim);
const Trace *sim_trace(const Simulator *sim);
int  sim_failed(const Simulator *sim);
void sim_destroy(Simulator *sim);

#endif
