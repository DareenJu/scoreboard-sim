# test3 - memory hazards and full instruction queue

cfg: ADD 5, LD/ST 4 with 2 units each; `trace_unit = ST0`.
Checks: ST after LD, LD after ST (value forwarded through memory), two parallel LDs of one address,
ST after LDs, an independent address (no stall), then 24 dependent ADDs that keep the 16-entry
instruction queue full while fetch is throttled.
