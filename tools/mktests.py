#!/usr/bin/env python3
"""Generates tests/test1..3 inputs (cfg.txt, memin.txt). Outputs are produced by sim and then
checked by hand against the cycle model in docs/documentation.md.
Usage: python3 tools/mktests.py"""
import os, struct

OPS = dict(LD=0, ST=1, ADD=2, SUB=3, MULT=4, DIV=5, HALT=6)
def enc(op, dst=0, s0=0, s1=0, imm=0):
    return (OPS[op] << 24) | (dst << 20) | (s0 << 16) | (s1 << 12) | imm
def fbits(x): return struct.unpack('<I', struct.pack('<f', x))[0]

def write(name, cfg, prog, data):
    d = os.path.join('tests', name); os.makedirs(d, exist_ok=True)
    keys = ['add','sub','mul','div','ld','st']
    with open(os.path.join(d, 'cfg.txt'), 'w', newline='\r\n') as f:
        for k in keys: f.write(f"{k}_nr_units = {cfg[k][0]}\n")
        for k in keys: f.write(f"{k}_delay = {cfg[k][1]}\n")
        f.write(f"trace_unit = {cfg['trace']}\n")
    mem = {i: w for i, w in enumerate(prog)}
    for a, v in data.items(): mem[a] = fbits(v)
    with open(os.path.join(d, 'memin.txt'), 'w', newline='\r\n') as f:
        for i in range(max(mem) + 1): f.write(f"{mem.get(i,0):08X}\n")

# test1: RAW chain through LD/MULT/ADD/SUB/DIV/ST, one unit of each type -> RAW + structural
write('test1', dict(add=(1,2), sub=(1,3), mul=(1,4), div=(1,6), ld=(1,3), st=(1,3), trace='MUL0'),
  [enc('LD',1,imm=20), enc('LD',2,imm=21), enc('MULT',3,1,2), enc('ADD',4,3,1),
   enc('SUB',5,4,2), enc('DIV',6,5,2), enc('ST',0,0,6,imm=30), enc('HALT')],
  {20: 2.0, 21: 3.0})

# test2: WAR (SUB F8 waits for ADD to read F8), WAW (LD F10 waits for ADD F10), long DIV
write('test2', dict(add=(1,3), sub=(1,2), mul=(2,5), div=(1,10), ld=(2,4), st=(1,2), trace='ADD0'),
  [enc('LD',6,imm=40),            # F6 = 5
   enc('DIV',0,2,6),              # F0 = F2/F6
   enc('ADD',10,0,8),             # F10 = F0+F8   (RAW on F0)
   enc('SUB',8,8,2),              # F8 = F8-F2    (WAR with the ADD, which reads F8)
   enc('LD',10,imm=41),           # F10 = mem[41] (WAW with the ADD)
   enc('MULT',12,10,6),           # F12 = F10*F6
   enc('MULT',13,6,6),            # F13 = F6*F6   (second MUL unit)
   enc('MULT',14,6,2),            # all MUL units busy -> structural stall
   enc('ST',0,0,12,imm=42), enc('HALT')],
  {40: 5.0, 41: 1.5})

# test3: memory hazards on one address, then enough ADDs to fill the 16-entry queue
prog = [enc('LD',1,imm=50),          # F1 = mem[50]
        enc('ST',0,0,2,imm=50),      # mem[50] = F2 (WAR through memory with the LD)
        enc('LD',3,imm=50),          # F3 = mem[50] (RAW through memory: must see F2)
        enc('LD',4,imm=50),          # second load of the same address (parallel reads ok)
        enc('ST',0,0,3,imm=50),      # mem[50] = F3 (WAW through memory)
        enc('ST',0,0,4,imm=51)]      # different address: independent
prog += [enc('ADD',5,5,1)] * 24      # long dependent chain -> instruction queue fills up
prog += [enc('HALT')]
write('test3', dict(add=(1,5), sub=(1,2), mul=(1,2), div=(1,2), ld=(2,4), st=(2,4), trace='ST0'),
      prog, {50: 7.0})
