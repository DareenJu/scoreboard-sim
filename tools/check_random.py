#!/usr/bin/env python3
"""Random check of sim against a second model written directly from the specification.

The simulator steps cycle by cycle over a unit table. This model has no clock and no table: it
goes over the instructions in program order and computes each cycle number from the earlier ones.
It also runs the program sequentially to get the expected registers and memory.
Usage: python3 tools/check_random.py [path/to/sim] [number of programs] [seed]"""
import os, random, struct, subprocess, sys, tempfile

TYPES = ['LD', 'ST', 'ADD', 'SUB', 'MUL', 'DIV']          # index = opcode

def f2u(x): return struct.unpack('<I', struct.pack('<f', x))[0]
def u2f(u): return struct.unpack('<f', struct.pack('<I', u))[0]
def single(x):
    try: return u2f(f2u(x))
    except OverflowError: return float('inf') if x > 0 else float('-inf')

def model(words, mem, units, delay, trace):
    regs, mem = [float(i) for i in range(16)], list(mem)
    done, fetch = [], []
    for pc, w in enumerate(words):
        op, dst, s0, s1, imm = w >> 24 & 15, w >> 20 & 15, w >> 16 & 15, w >> 12 & 15, w & 0xFFF
        t = TYPES[op]
        fi = None if t == 'ST' else dst
        fj = s0 if op >= 2 else None
        fk = s1 if op >= 1 else None
        # fetch: one per cycle, waits for a place in the 16-entry queue
        f = 0 if pc == 0 else fetch[-1] + 1
        if pc >= 16: f = max(f, done[pc - 16]['iss'] + 1)
        fetch.append(f)
        # issue: in order, WAW, free unit
        iss = f + 1
        if done: iss = max(iss, done[-1]['iss'] + 1)
        for d in done:
            if fi is not None and d['fi'] == fi: iss = max(iss, d['wr'] + 1)
        free = [max([d['wr'] + 1 for d in done if d['unit'] == f'{t}{k}'], default=0)
                for k in range(units[t])]
        iss = max(iss, min(free))
        unit = f'{t}{next(k for k, x in enumerate(free) if x <= iss)}'
        # read operands: RAW through registers, then conflicts through memory
        def producer(r):
            return next((d for d in reversed(done) if r is not None and d['fi'] == r), None)
        pj, pk = producer(fj), producer(fk)
        ro = max([iss] + [p['wr'] for p in (pj, pk) if p]
                 + [d['wr'] for d in done if op < 2 and d['op'] < 2 and d['imm'] == imm
                    and (op == 1 or d['op'] == 1)]) + 1
        end = ro + delay[t] - 1
        # write result: WAR
        wr = max([end] + [d['ro'] for d in done if fi is not None and fi in (d['fj'], d['fk'])]) + 1
        done.append(dict(w=w, pc=pc, op=op, unit=unit, fi=fi, fj=fj, fk=fk, imm=imm,
                         pj=pj, pk=pk, iss=iss, ro=ro, end=end, wr=wr))
        # values, sequentially
        if t == 'LD': regs[dst] = u2f(mem[imm])
        elif t == 'ST': mem[imm] = f2u(regs[s1])
        else:
            a, b = regs[s0], regs[s1]
            regs[dst] = single(a + b if t == 'ADD' else a - b if t == 'SUB' else a * b if t == 'MUL' else a / b)
    inst = [f"{d['w']:08x} {d['pc']} {d['unit']} {d['iss']} {d['ro']} {d['end']} {d['wr']}" for d in done]
    r = lambda x: '-' if x is None else f'F{x}'
    tu = []
    for d in done:
        if d['unit'] != trace: continue
        for c in range(d['iss'] + 1, d['wr'] + 1):
            wait = [p is not None and p['wr'] >= c for p in (d['pj'], d['pk'])]
            q = [p['unit'] if x else '-' for p, x in zip((d['pj'], d['pk']), wait)]
            rdy = ['Yes' if not x and c <= d['ro'] else 'No' for x in wait]
            tu.append(' '.join([str(c), trace, r(d['fi']), r(d['fj']), r(d['fk'])] + q + rdy))
    while mem and mem[-1] == 0: mem.pop()
    return [f'{m:08x}' for m in mem], [f'{x:f}' for x in regs], inst, tu

def random_case(rnd):
    n, nreg = rnd.choice([3, 10, 30, 80]), rnd.choice([2, 4, 16])     # few registers -> many hazards
    base, naddr = rnd.choice([(200, 2), (200, 8), (4090, 6)])
    top = rnd.choice([1, 3, 12, 40])
    units = {t: rnd.randint(1, rnd.choice([1, 3, 12])) for t in TYPES}
    delay = {t: rnd.randint(1, top) for t in TYPES}
    ops = rnd.choice([[0, 1], [2, 3], [0, 1, 2, 3, 4, 5]])
    words = [rnd.choice(ops) << 24 | rnd.randrange(nreg) << 20 | rnd.randrange(nreg) << 16
             | rnd.randrange(nreg) << 12 | base + rnd.randrange(naddr) for _ in range(n)]
    mem = words + [6 << 24] + [0] * (4095 - n)
    for a in range(naddr): mem[base + a] = f2u(rnd.randint(-40, 40) / 4)
    t = rnd.choice([TYPES[o] for o in ops])
    return words, mem, units, delay, f'{t}{rnd.randrange(units[t])}'

def main():
    sim = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else './sim')
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 2000
    rnd = random.Random(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
    tested = skipped = lines = 0
    with tempfile.TemporaryDirectory() as d:
        p = [os.path.join(d, x + '.txt') for x in
             ('cfg', 'memin', 'memout', 'regout', 'traceinst', 'traceunit')]
        while tested < count:
            words, mem, units, delay, trace = random_case(rnd)
            try: want = model(words, mem, units, delay, trace)
            except ZeroDivisionError: skipped += 1; continue
            if any(x in ('nan', 'inf', '-inf') for x in want[1]): skipped += 1; continue
            with open(p[0], 'w') as f:
                for t in TYPES: f.write(f'{t.lower()}_nr_units = {units[t]}\n{t.lower()}_delay = {delay[t]}\n')
                f.write(f'trace_unit = {trace}\n')
            with open(p[1], 'w') as f: f.write(''.join(f'{m:08X}\n' for m in mem))
            subprocess.run([sim] + p, check=True)
            for path, w in zip(p[2:], want):
                got = open(path).read().split('\n')[:-1]
                if got != w:
                    i = next((i for i, (a, b) in enumerate(zip(got, w)) if a != b), min(len(got), len(w)))
                    print(f'MISMATCH program {tested} {os.path.basename(path)} line {i + 1}')
                    print(' sim  :', got[i:i + 1], '\n model:', w[i:i + 1])
                    print(open(p[0]).read()); print('\n'.join(f'{x:08x}' for x in words)); sys.exit(1)
                lines += len(w)
            tested += 1
    print(f'{tested} random programs, {lines} output lines, 0 mismatches ({skipped} skipped: x/0, inf or nan)')

if __name__ == '__main__': main()
