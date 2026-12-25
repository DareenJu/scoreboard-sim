#!/bin/sh
# Linux/macOS version of run_tests.bat. Usage: ./run_tests.sh [path/to/sim]  (default ./sim)
SIM=${1:-./sim}
[ -x "$SIM" ] || { echo "sim not found at $SIM (run: make)"; exit 1; }
mkdir -p out
FAIL=0
for D in examples/* tests/*; do
  [ -f "$D/cfg.txt" ] && [ -f "$D/memout.txt" ] || continue
  O=out/$(basename "$D"); mkdir -p "$O"
  "$SIM" "$D/cfg.txt" "$D/memin.txt" "$O/memout.txt" "$O/regout.txt" "$O/traceinst.txt" "$O/traceunit.txt"
  for F in memout regout traceinst traceunit; do
    if diff -q --strip-trailing-cr "$D/$F.txt" "$O/$F.txt" >/dev/null; then echo " ok  $D $F.txt"
    else echo "FAIL $D $F.txt"; FAIL=1; fi
  done
done
[ $FAIL -eq 0 ] && echo "ALL PASSED" || { echo "SOME TESTS FAILED"; exit 1; }
