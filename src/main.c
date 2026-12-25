/* main.c - sim.exe cfg.txt memin.txt memout.txt regout.txt traceinst.txt traceunit.txt */
#include <stdio.h>
#include "config.h"
#include "memory.h"
#include "scoreboard.h"
#include "trace.h"

/* Loads the inputs, runs the clock until the program ends and writes the four output files.
 * Exit code: 0 on success, 1 on a usage, file or simulation error. */
int main(int argc, char *argv[])
{
    if (argc != 7) {
        fprintf(stderr, "usage: sim.exe cfg.txt memin.txt memout.txt regout.txt traceinst.txt traceunit.txt\n");
        return 1;
    }
    static Config cfg;
    static MachineState st;

    if (config_load(argv[1], &cfg) != 0) return 1;
    state_init(&st);
    if (memin_load(argv[2], &st) != 0) return 1;

    Simulator *sim = sim_create(&cfg, &st);
    if (!sim) return 1;
    while (sim_step(sim)) { }

    int rc = sim_failed(sim) ? 1 : 0;
    if (memout_write(argv[3], &st) != 0) rc = 1;
    if (regout_write(argv[4], &st) != 0) rc = 1;
    if (trace_write_inst(argv[5], sim_trace(sim)) != 0) rc = 1;
    if (trace_write_unit(argv[6], sim_trace(sim)) != 0) rc = 1;
    sim_destroy(sim);
    return rc;
}
