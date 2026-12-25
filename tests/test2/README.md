# test2 - WAR, WAW, structural

cfg: ADD 3, SUB 2, MUL 5 (2 units), DIV 10, LD 4 (2 units), ST 2; `trace_unit = ADD0`.
Checks: WAR (SUB writes F8 only after ADD has read it, cycle after ADD's RO), WAW (LD F10 issues
only after ADD F10 wrote back), third MULT stalls issue until a MUL unit is free, long DIV latency.
