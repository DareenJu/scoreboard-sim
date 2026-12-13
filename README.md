# Scoreboard Simulator — Computer Architecture, TAU, Semester A 2026–27 (תשפ״ז)

Course 0512.4461. Pair project: **Dareen Jubran** & **Adan Shawahni**.

A cycle-accurate simulator of a floating-point CPU with a **scoreboard**
(non-pipelined FUs, configurable counts and delays, 16 FP registers, 4096-word memory).
Written in C, built with Visual Studio Community 2026 into `sim.exe`.

## Run

```
sim.exe cfg.txt memin.txt memout.txt regout.txt traceinst.txt traceunit.txt
```

Inputs: `cfg.txt`, `memin.txt`. Outputs: `memout.txt`, `regout.txt`, `traceinst.txt`, `traceunit.txt`.

## Layout

| Path | What |
|---|---|
| `src/isa.h` | Opcodes, instruction field decoding |
| `src/config.c/.h` | Parse `cfg.txt` (`add_nr_units = 2`, `trace_unit = ADD0`, ...) |
| `src/memory.c/.h` | Load `memin.txt`, write `memout.txt`, FP registers, `regout.txt` |
| `src/scoreboard.c/.h` | Fetch / instruction queue, Issue, Read Operands, Execute, Write Result |
| `src/trace.c/.h` | `traceinst.txt` and `traceunit.txt` |
| `src/main.c` | Argument handling, main clock loop |
| `examples/example_081126/` | Course-provided sample input/output (reference) |
| `tests/test1..3/` | Our 3 required test folders (inputs + outputs) |
| `docs/` | External documentation (required for submission) |
| `run_tests.bat` | Runs `sim.exe` on every example/test and compares outputs |

## Who does what

| Module | Owner | Status |
|---|---|---|
| config + memory + regout | | |
| scoreboard core (issue / RO / exec / WB) | | |
| fetch + instruction queue | | |
| traces | | |
| tests + docs | both | |

## Key rules from the spec (easy to miss)

- Cycle 0: fetch of the first instruction. Issue of it at cycle 1. Decode is part of issue.
- Instruction queue holds 16; fetch at most 1 per cycle while there is room.
- Read Operands cycle = first Exec cycle. With delay 2, Exec ends 1 cycle after RO. Write Result starts 1 cycle after Exec end.
- ST also gets a Write Result cycle (no destination register).
- Memory: parallel reads to one address are fine; no read+write or write+write to the same address at the same time.
- Registers start as F[i] = i (float). `regout.txt` prints decimals (`%f`, see example).
- `traceinst.txt`: one line per instruction except HALT, **in issue order**.
- `traceunit.txt`: one line per cycle that `trace_unit` is busy. Qj/Qk = unit name or `-`, Rj/Rk = `Yes`/`No`.
- `memin.txt` may stop early; the rest of memory is zero.

## Workflow

1. `git pull` before you start.
2. Work on a branch (`git checkout -b fetch-queue`) or coordinate who edits which file.
3. Small commits, clear messages. `git push`. Open a PR or tell your partner.
4. Before pushing: build in VS and run `run_tests.bat`. Don't push code that doesn't build.

## Setting up the Visual Studio solution (one time, one of us)

1. VS 2026: *Create a new project* → **Empty Project (C++)** → name `sim`, location = this repo folder.
2. Add the files in `src/` (*Add → Existing Item*). They are `.c`, so they compile as C.
3. Project Properties → Advanced → Target name `sim`. Add `_CRT_SECURE_NO_WARNINGS` under C/C++ → Preprocessor.
4. Build → commit the `.sln` and `.vcxproj` (the `.gitignore` already skips build output and `.vs/`).

Submission deadline: see Moodle (syllabus says submission week of early January).
