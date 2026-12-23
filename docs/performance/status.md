# Lag work: status (stopped on 23 Dec 2026, to continue later)

Done: ZH_PERF timers (see measuring.md). They build with VC6 and stayed in sync over 12 game minutes.

First numbers, rough (PC was busy with other builds and games). One 8-player match
(5 Hard, 3 Brutal AI), headless, game minutes 0 to 14:

- Objects: average 674, most 1322.
- One game step: average 2.9 ms of 33 ms, worst 73 ms.
- Unit updates 1.6 ms, AI 0.9 ms (path finding 0.5 ms, worst 58 ms).

This is only the early game. There are no late-game or drawing numbers yet, so the cause of the lag
is not known.

Next:

1. Simulation: a whole long 8-player match (the test match ends at minute 49), on a quiet PC.
2. Drawing: the same match in a window, late game.
3. Improve the biggest cause and compare checksums before and after.

On HEPHAESTUS: E:\Dev\zh-perf (build), E:\Dev\zh-perf-out\STATUS.md (more notes).
