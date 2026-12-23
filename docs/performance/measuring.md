# Measuring what makes big matches slow

## Switch it on

Set the environment variable `ZH_PERF` to an output file before you start the game.
The game then adds one block of rows to the file every 300 game steps (10 seconds of game time).
Without the variable, nothing is measured.

    set ZH_PERF=E:\Dev\zh-perf-out\match1.csv
    generalszh.exe -headless -replay <file.rep>

    python scripts/perf/report.py match1.csv 30        (only from game minute 30)

The timers only read the clock. They do not change the game simulation.
All players in a multiplayer match must still use the same exe file.

## What the columns mean

- `section`: a part of the main loop. Sections overlap: `Logic` contains `LogicObjectUpdates`,
  which contains the `module` rows. `PartitionQuery` (search for nearby objects), `FindPath` and
  `PathExists` are called from several of the other parts.
- `module`: time in one kind of unit behaviour, by its class name.
- `worst ms`: the longest single call. A game step has 33 ms at normal speed.

## Workloads

- Simulation: replay a long 8-player match with `-headless`.
- Drawing: replay the same match in a window (without `-headless`). The camera position
  changes the drawing time, so compare runs only with the same camera.

## Rules for a fair measurement

- One game at a time, and no builds or other test matches at the same time.
- Compare builds made with the same compiler and preset.
