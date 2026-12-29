# Scoreboard Simulator — Computer Architecture, TAU, Semester A 2026–27 (תשפ״ז)

Course 0512.4461. Pair project: **Dareen Jubran** & **Adan Shawahni**.

A cycle-accurate simulator of a floating-point CPU with a **scoreboard**
(non-pipelined FUs, configurable counts and delays, 16 FP registers, 4096-word memory).
Written in C, built with Visual Studio Community 2026 into `sim.exe`.

## Build and test

- Windows (official): Visual Studio solution, see "Setting up the Visual Studio solution" below; then `run_tests.bat`.
- Linux/macOS: `make test`.
- GitHub Actions (`.github/workflows/ci.yml`) builds with gcc and with MSVC and runs every example and test on each push.

Details, cycle model and test descriptions: `docs/documentation.md`.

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
| `run_tests.bat` / `run_tests.sh` | Run the simulator on every example/test and compare outputs (`make test` on Linux) |
| `examples/lecture_run/` | The 5-instruction run from the lecture slides, expected values typed from the slides |
| `tools/check_random.py` | Compares sim with a second model on random programs |
| `tools/mktests.py` | Generates the inputs of tests 1-3 |

## Who does what

| Module | Owner | Status |
|---|---|---|
| config + memory + regout | | done |
| scoreboard core (issue / RO / exec / WB) | | done |
| fetch + instruction queue | | done |
| traces | | done |
| tests + docs | both | done (see `docs/documentation.md`, review the assumptions in section 6) |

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

## Visual Studio solution

`sim.sln` / `sim.vcxproj` are in the repo root (C, x64, target name `sim`, `_CRT_SECURE_NO_WARNINGS`
set). Open `sim.sln` in Visual Studio 2026, press *Build Solution*, then run `run_tests.bat`
(default path `x64\Debug\sim.exe`). If VS asks to retarget the platform toolset, accept.

Submission deadline: see Moodle (syllabus says submission week of early January).
