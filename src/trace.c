/* trace.c - trace file writers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "trace.h"

/* Starts with two empty record arrays; they are allocated on first use. */
void trace_init(Trace *t) { memset(t, 0, sizeof *t); }

/* Releases both record arrays and leaves the trace empty. */
void trace_free(Trace *t)
{
    free(t->insts);
    free(t->units);
    memset(t, 0, sizeof *t);
}

/* Appends the record of a newly issued instruction, doubling the array when it is full. The
 * other cycle fields are filled in later through the returned index. */
int trace_inst_add(Trace *t, uint32_t inst, int pc, const char *unit, int issue)
{
    if (t->ninst == t->capinst) {
        t->capinst = t->capinst ? t->capinst * 2 : 64;
        t->insts = realloc(t->insts, (size_t)t->capinst * sizeof *t->insts);
        if (!t->insts) { fprintf(stderr, "out of memory\n"); exit(1); }
    }
    InstRec *r = &t->insts[t->ninst];
    memset(r, 0, sizeof *r);
    r->inst = inst;
    r->pc = pc;
    strncpy(r->unit, unit, sizeof r->unit - 1);
    r->issue = issue;
    return t->ninst++;
}

/* Appends one traceunit line (a copy of u), doubling the array when it is full. */
void trace_unit_add(Trace *t, const UnitRec *u)
{
    if (t->nunit == t->capunit) {
        t->capunit = t->capunit ? t->capunit * 2 : 256;
        t->units = realloc(t->units, (size_t)t->capunit * sizeof *t->units);
        if (!t->units) { fprintf(stderr, "out of memory\n"); exit(1); }
    }
    t->units[t->nunit++] = *u;
}

/* Writes traceinst.txt, one line per instruction in issue order. Returns 0, or -1 on error. */
int trace_write_inst(const char *path, const Trace *t)
{
    FILE *f = fopen(path, "w");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return -1; }
    for (int i = 0; i < t->ninst; i++) {
        const InstRec *r = &t->insts[i];
        fprintf(f, "%08x %d %s %d %d %d %d\n", (unsigned)r->inst, r->pc, r->unit,
                r->issue, r->ro, r->end, r->wr);
    }
    fclose(f);
    return 0;
}

/* Writes traceunit.txt, one line per busy cycle of trace_unit. Returns 0, or -1 on error. */
int trace_write_unit(const char *path, const Trace *t)
{
    FILE *f = fopen(path, "w");
    if (!f) { fprintf(stderr, "cannot write %s\n", path); return -1; }
    for (int i = 0; i < t->nunit; i++) {
        const UnitRec *u = &t->units[i];
        fprintf(f, "%d %s %s %s %s %s %s %s %s\n", u->cycle, u->unit, u->fi, u->fj, u->fk,
                u->qj, u->qk, u->rj ? "Yes" : "No", u->rk ? "Yes" : "No");
    }
    fclose(f);
    return 0;
}
