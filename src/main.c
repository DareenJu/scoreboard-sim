/* main.c - sim.exe cfg.txt memin.txt memout.txt regout.txt traceinst.txt traceunit.txt */
#include <stdio.h>
#include "config.h"
#include "memory.h"
#include "scoreboard.h"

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

    memout_write(argv[3], &st);
    regout_write(argv[4], &st);
    /* TODO: write traceinst (argv[5]) and traceunit (argv[6]) */
    sim_destroy(sim);
    return 0;
}
