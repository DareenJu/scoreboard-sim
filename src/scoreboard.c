/* scoreboard.c - the scoreboard algorithm.
 *
 * CYCLE MODEL (this decides every timing edge case):
 *   All decisions in cycle c are taken from the state at the START of cycle c, i.e. the
 *   state left by cycle c-1. Decisions are collected first and applied afterwards, so the
 *   order in which stages are written below does not matter.
 *   Consequences:
 *     - traceunit shows the state at the start of the cycle.
 *     - an operand written back in cycle c can be read (RO) at c+1 at the earliest.
 *     - a unit freed by Write Result in cycle c can be issued to at c+1 at the earliest.
 *     - an instruction fetched in cycle c can be issued at c+1 at the earliest.
 *     - a Write Result that has to wait for a WAR reader waits until the cycle AFTER
 *       the reader's Read Operands.
 *   Timing of one instruction: RO = first execute cycle, end = RO + delay - 1, WR >= end + 1.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "scoreboard.h"
#include "isa.h"

/* Stage of a busy unit: waiting to read its operands, or executing / waiting to write. */
typedef enum { ST_ISSUED = 0, ST_EXEC } UnitStage;

/* One row of the functional unit status table. */
typedef struct {
    int busy;
    FuType type;
    char name[16];
    int op;
    int fi, fj, fk;      /* register numbers, -1 = unused */
    int qj, qk;          /* producing unit index, -1 = none */
    int rj, rk;          /* operand ready (or unused) and not yet read */
    UnitStage stage;
    int end_cycle;       /* last execute cycle (valid in ST_EXEC) */
    long seq;            /* issue order */
    int addr;            /* LD/ST address */
    int rec;             /* index into trace insts */
    float result;        /* ALU result / LD value is read at WR */
    uint32_t store_bits; /* ST data, captured at RO */
} Unit;

/* One instruction queue entry; fetch_cycle prevents issue in the cycle of the fetch. */
typedef struct { uint32_t word; int pc; int fetch_cycle; } IqEntry;

/* Complete simulator state. The instruction queue is a ring buffer: iq_head is the oldest
 * entry and iq_count the number of entries. */
struct Simulator {
    const Config *cfg;
    MachineState *st;
    int cycle;
    int nunits;
    Unit *u;
    int type_first[FU_TYPE_COUNT];   /* index of first unit of each type */
    IqEntry iq[IQ_SIZE];
    int iq_head, iq_count;
    int pc;
    int fetch_stopped;               /* HALT fetched or pc ran off memory */
    int halted;                      /* HALT issued: no more issue */
    long next_seq;
    long long max_cycles;            /* upper bound on the run length, see sim_create */
    int failed;
    Trace trace;
};

/* Formats register r as "F<r>", or "-" when the field is unused (r < 0). */
static const char *reg_name(char *buf, size_t size, int r)
{
    if (r < 0) snprintf(buf, size, "-"); else snprintf(buf, size, "F%d", r);
    return buf;
}

/* Allocates the simulator and builds the unit table from cfg: units of the same type are
 * adjacent and numbered from 0. Returns NULL if out of memory. */
Simulator *sim_create(const Config *cfg, MachineState *st)
{
    Simulator *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->cfg = cfg;
    s->st = st;
    for (int t = 0; t < FU_TYPE_COUNT; t++) {
        s->type_first[t] = s->nunits;
        s->nunits += cfg->nr_units[t];
    }
    s->u = calloc((size_t)(s->nunits ? s->nunits : 1), sizeof *s->u);
    if (!s->u) { free(s); return NULL; }
    int k = 0;
    for (int t = 0; t < FU_TYPE_COUNT; t++)
        for (int i = 0; i < cfg->nr_units[t]; i++, k++) {
            s->u[k].type = (FuType)t;
            snprintf(s->u[k].name, sizeof s->u[k].name, "%s%d", fu_type_name((FuType)t), i);
        }
    /* Safety stop. Even if no two instructions overlap, each one takes at most delay + 3 cycles
     * (issue, execute, write result, stall), so a longer run can only be a simulator bug. */
    int max_delay = 1;
    for (int t = 0; t < FU_TYPE_COUNT; t++)
        if (cfg->delay[t] > max_delay) max_delay = cfg->delay[t];
    s->max_cycles = (long long)(MEM_SIZE + 1) * ((long long)max_delay + 3);
    trace_init(&s->trace);
    return s;
}

/* Maps an opcode to the unit type that executes it. HALT is handled before this call. */
static FuType op_to_type(int op)
{
    switch (op) {
    case OP_LD:   return FU_LD;
    case OP_ST:   return FU_ST;
    case OP_ADD:  return FU_ADD;
    case OP_SUB:  return FU_SUB;
    case OP_MULT: return FU_MUL;
    default:      return FU_DIV;
    }
}

/* portable case-insensitive compare (strcasecmp does not exist in MSVC) */
static int ieq(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return *a == *b;
}

/* True for units that access memory (LD and ST). */
static int is_mem(const Unit *x) { return x->type == FU_LD || x->type == FU_ST; }

/* True while at least one instruction is still in a unit. */
static int any_busy(const Simulator *s)
{
    for (int i = 0; i < s->nunits; i++) if (s->u[i].busy) return 1;
    return 0;
}

/* Records a traceunit line for this cycle if the unit named by trace_unit is busy. */
static void snapshot_trace_unit(Simulator *s)
{
    for (int i = 0; i < s->nunits; i++) {
        const Unit *x = &s->u[i];
        if (!x->busy || !ieq(x->name, s->cfg->trace_unit)) continue;
        UnitRec r;
        memset(&r, 0, sizeof r);
        r.cycle = s->cycle;
        strcpy(r.unit, x->name);
        reg_name(r.fi, sizeof r.fi, x->fi);
        reg_name(r.fj, sizeof r.fj, x->fj);
        reg_name(r.fk, sizeof r.fk, x->fk);
        strcpy(r.qj, x->qj < 0 ? "-" : s->u[x->qj].name);
        strcpy(r.qk, x->qk < 0 ? "-" : s->u[x->qk].name);
        r.rj = x->rj; r.rk = x->rk;
        trace_unit_add(&s->trace, &r);
    }
}

/* WAR: unit x may not write its result while an earlier instruction still has to read
 * the old value of that register. */
static int war_blocked(const Simulator *s, int xi)
{
    const Unit *x = &s->u[xi];
    if (x->fi < 0) return 0;
    for (int i = 0; i < s->nunits; i++) {
        const Unit *y = &s->u[i];
        if (i == xi || !y->busy) continue;
        if ((y->fj == x->fi && y->rj) || (y->fk == x->fi && y->rk)) return 1;
    }
    return 0;
}

/* Memory hazard: an LD/ST may not start (RO) while an earlier, not yet completed LD/ST to the
 * same address exists, unless both are loads. This keeps conflicting accesses in program
 * order and never lets a read overlap a write, or two writes overlap. */
static int mem_blocked(const Simulator *s, int xi)
{
    const Unit *x = &s->u[xi];
    for (int i = 0; i < s->nunits; i++) {
        const Unit *y = &s->u[i];
        if (i == xi || !y->busy || !is_mem(y)) continue;
        if (y->seq < x->seq && y->addr == x->addr && (x->type == FU_ST || y->type == FU_ST))
            return 1;
    }
    return 0;
}

/* Single-precision result of an arithmetic instruction. */
static float compute(int op, float a, float b)
{
    switch (op) {
    case OP_ADD:  return a + b;
    case OP_SUB:  return a - b;
    case OP_MULT: return a * b;
    default:      return a / b;
    }
}

/* Reinterpret the 32 bits of a float as a memory word, and back (no numeric conversion). */
static uint32_t f2u(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float    u2f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

/* Simulates one clock cycle: trace the state, decide what every stage does from the
 * start-of-cycle state, then apply the decisions. Return value: see scoreboard.h. */
int sim_step(Simulator *s)
{
    if (s->failed) return 0;
    if (s->cycle > s->max_cycles) {
        fprintf(stderr, "simulation exceeded %lld cycles (deadlock?)\n", s->max_cycles);
        s->failed = 1;
        return 0;
    }
    const int c = s->cycle;
    const int n = s->nunits;

    snapshot_trace_unit(s);

    /* ---------- decisions, all from the start-of-cycle state ---------- */
    char *do_ro = calloc((size_t)(n ? n : 1), 1);
    char *do_wr = calloc((size_t)(n ? n : 1), 1);
    if (!do_ro || !do_wr) { fprintf(stderr, "out of memory\n"); exit(1); }

    for (int i = 0; i < n; i++) {
        Unit *x = &s->u[i];
        if (!x->busy) continue;
        if (x->stage == ST_ISSUED) {
            int ready = (x->fj < 0 || x->rj) && (x->fk < 0 || x->rk);
            if (ready && !(is_mem(x) && mem_blocked(s, i))) do_ro[i] = 1;
        } else if (x->stage == ST_EXEC) {
            if (c >= x->end_cycle + 1 && !war_blocked(s, i)) do_wr[i] = 1;
        }
    }

    /* issue: in order, one per cycle, from the head of the instruction queue */
    int issue_unit = -1;
    uint32_t iw = 0; int ipc = 0, i_is_halt = 0, do_issue = 0;
    if (!s->halted && s->iq_count > 0 && s->iq[s->iq_head].fetch_cycle < c) {
        iw = s->iq[s->iq_head].word;
        ipc = s->iq[s->iq_head].pc;
        int op = (int)INST_OPCODE(iw);
        if (op > OP_HALT || op == OP_HALT) {          /* HALT (unknown opcodes act as HALT) */
            do_issue = 1; i_is_halt = 1;
        } else {
            FuType t = op_to_type(op);
            if (s->cfg->nr_units[t] == 0) {
                fprintf(stderr, "pc %d needs a %s unit but cfg has none\n", ipc, fu_type_name(t));
                s->failed = 1;
                free(do_ro); free(do_wr);
                return 0;
            }
            int fi = (op == OP_ST) ? -1 : (int)INST_DST(iw);
            int free_unit = -1;
            for (int k = 0; k < s->cfg->nr_units[t]; k++)
                if (!s->u[s->type_first[t] + k].busy) { free_unit = s->type_first[t] + k; break; }
            int waw = 0;
            if (fi >= 0)
                for (int k = 0; k < n; k++)
                    if (s->u[k].busy && s->u[k].fi == fi) { waw = 1; break; }
            if (free_unit >= 0 && !waw) { do_issue = 1; issue_unit = free_unit; }
        }
    }

    /* ---------- apply ---------- */

    /* issue (uses producer info from the start-of-cycle state) */
    if (do_issue) {
        int op = (int)INST_OPCODE(iw);
        s->iq_head = (s->iq_head + 1) % IQ_SIZE;
        s->iq_count--;
        if (i_is_halt) {
            s->halted = 1;
        } else {
            Unit *x = &s->u[issue_unit];
            x->busy = 1;
            x->op = op;
            x->fi = (op == OP_ST) ? -1 : (int)INST_DST(iw);
            x->fj = (op == OP_LD || op == OP_ST) ? -1 : (int)INST_SRC0(iw);
            x->fk = (op == OP_LD) ? -1 : (int)INST_SRC1(iw);   /* ST stores F[SRC1] */
            x->qj = x->qk = -1;
            for (int k = 0; k < n; k++) {
                if (!s->u[k].busy || k == issue_unit || s->u[k].fi < 0) continue;
                if (x->fj >= 0 && s->u[k].fi == x->fj) x->qj = k;
                if (x->fk >= 0 && s->u[k].fi == x->fk) x->qk = k;
            }
            /* an unused operand waits for nobody, so its flag is Yes until Read Operands */
            x->rj = (x->qj < 0);
            x->rk = (x->qk < 0);
            x->stage = ST_ISSUED;
            x->seq = s->next_seq++;
            x->addr = (int)INST_IMM(iw);
            x->rec = trace_inst_add(&s->trace, iw, ipc, x->name, c);
        }
    }

    /* read operands + start execute */
    for (int i = 0; i < n; i++) {
        if (!do_ro[i]) continue;
        Unit *x = &s->u[i];
        float a = x->fj >= 0 ? s->st->regs[x->fj] : 0.0f;
        float b = x->fk >= 0 ? s->st->regs[x->fk] : 0.0f;
        if (x->type == FU_ST) x->store_bits = f2u(b);
        else if (x->type != FU_LD) x->result = compute(x->op, a, b);
        x->rj = x->rk = 0;
        x->stage = ST_EXEC;
        x->end_cycle = c + s->cfg->delay[x->type] - 1;
        InstRec *r = &s->trace.insts[x->rec];
        r->ro = c;
        r->end = x->end_cycle;
    }

    /* write result */
    for (int i = 0; i < n; i++) {
        if (!do_wr[i]) continue;
        Unit *x = &s->u[i];
        if (x->type == FU_ST)      s->st->mem[x->addr] = x->store_bits;
        else if (x->type == FU_LD) s->st->regs[x->fi] = u2f(s->st->mem[x->addr]);
        else                       s->st->regs[x->fi] = x->result;
        s->trace.insts[x->rec].wr = c;
        /* release dependants and the unit itself */
        for (int k = 0; k < n; k++) {
            if (!s->u[k].busy || k == i) continue;
            if (s->u[k].qj == i) { s->u[k].qj = -1; s->u[k].rj = 1; }
            if (s->u[k].qk == i) { s->u[k].qk = -1; s->u[k].rk = 1; }
        }
        x->busy = 0;
    }

    /* fetch: one instruction per cycle while the queue had room at the start of the cycle */
    int room = (s->iq_count + (do_issue ? 1 : 0)) < IQ_SIZE;   /* start-of-cycle occupancy */
    if (!s->fetch_stopped && room) {
        if (s->pc >= MEM_SIZE) {
            s->fetch_stopped = 1;
        } else {
            uint32_t w = s->st->mem[s->pc];
            int slot = (s->iq_head + s->iq_count) % IQ_SIZE;
            s->iq[slot].word = w;
            s->iq[slot].pc = s->pc;
            s->iq[slot].fetch_cycle = c;
            s->iq_count++;
            if ((int)INST_OPCODE(w) >= OP_HALT) s->fetch_stopped = 1;
            s->pc++;
        }
    }

    free(do_ro);
    free(do_wr);
    s->cycle++;

    int drained_front = s->halted || (s->fetch_stopped && s->iq_count == 0);
    return !(drained_front && !any_busy(s));
}

/* Access to the collected trace and to the error flag. */
const Trace *sim_trace(const Simulator *s) { return &s->trace; }
int sim_failed(const Simulator *s) { return s->failed; }

/* Frees everything allocated by sim_create; NULL is allowed. */
void sim_destroy(Simulator *s)
{
    if (!s) return;
    trace_free(&s->trace);
    free(s->u);
    free(s);
}
