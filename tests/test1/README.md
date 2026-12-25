# test1 - RAW chain, structural stall

cfg: one unit of every type (ADD 2, SUB 3, MUL 4, DIV 6, LD 3, ST 3), `trace_unit = MUL0`.
Program: LD F1; LD F2; MULT F3=F1*F2; ADD F4=F3+F1; SUB F5=F4-F2; DIV F6=F5/F2; ST [30]=F6; HALT.
Checks: each instruction waits for its producer (RO one cycle after the producer's WR); the second
LD waits for the only LD unit; traceunit follows the MULT while it waits for F2.
