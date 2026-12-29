/* trace.h - traceinst.txt and traceunit.txt output. */
#ifndef TRACE_H
#define TRACE_H
#include <stdint.h>

/* traceinst line: instruction(8 hex) pc unit issued read_operands end_execute write_result */
typedef struct {
    uint32_t inst;
    int pc;
    char unit[16];
    int issue, ro, end, wr;
} InstRec;

/* traceunit line: cycle unit Fi Fj Fk Qj Qk Rj Rk */
typedef struct {
    int cycle;
    char unit[16];
    char fi[12], fj[12], fk[12];   /* "F5" or "-" */
    char qj[16], qk[16];        /* unit name or "-" */
    int rj, rk;                 /* 1 = Yes, 0 = No */
} UnitRec;

typedef struct {
    InstRec *insts; int ninst, capinst;
    UnitRec *units; int nunit, capunit;
} Trace;

void trace_init(Trace *t);
void trace_free(Trace *t);

/* Records a new instruction at issue time; returns its index (issue order). */
int  trace_inst_add(Trace *t, uint32_t inst, int pc, const char *unit, int issue);
void trace_unit_add(Trace *t, const UnitRec *r);

int trace_write_inst(const char *path, const Trace *t);
int trace_write_unit(const char *path, const Trace *t);

#endif
