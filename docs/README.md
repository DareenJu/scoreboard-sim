# Documentation (to submit)

The spec requires external documentation describing the project in general, plus a description of the tests we ran.

Suggested outline:
1. Overview: what the simulator does, how to build and run.
2. Data structures: FU status table, register result status, instruction queue, timing records.
3. Cycle order: in what order the stages are evaluated within one cycle, and why (this decides all the timing edge cases).
4. Memory hazard handling (same-address LD/ST).
5. Tests: test1–3, what each checks, cfg used, results.
