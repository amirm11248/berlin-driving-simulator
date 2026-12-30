# M1 performance protocol

**Pending Mac application run.** There is no measured M1 gain or energy result for this revision. The earlier approximately 28 FPS at a 30 cap came from a mostly stopped drive. It cannot serve as an active comparison.

Keep Manual at 30 for first use. Cool 30 limits upper facade textures to nearby tiles after relaunch. Balanced 30 retains full detail. Smooth 60 is experimental. Diagnostic respects manual cap. Auto cap fallback is optional. Pacing.h samples 120-frame windows, responds to serious thermal state or sustained over-budget p95 and waits for 60 s of nominal headroom to restore. Auto first limits upper facade textures to tiles within 240 then 185 m, with 15 m hysteresis. A third tier can cap 60 at 30. Relaunch after enabling Auto to build the tiles. Critical state pauses interactive driving and aborts timed runs. Paused interactive menus request at most 20 FPS. No automatic cosmetic ladder is validated.

## Matched measurement on Mac

Run from the root after a Release build. Close background workloads. Record ambient temperature, power mode, battery or adapter, display scaling and refresh, exact build and startup state. Allow comparable cooldown.

```sh
tools/fahrschule/bench --scenario city-active --seed 421 --minutes 10 --ffb mock --label base
tools/fahrschule/bench --scenario city-active --seed 421 --minutes 10 --ffb mock --deadlines --label candidate
tools/fahrschule/bench --compare base candidate
```

These compare deadline pacing on the same revision. For a historical comparison instrument a separate clean base worktree identically and preserve both reports. Do not substitute a current flags-off run for the old binary. Change one option per experiment. Use `--cells` for 256 m scenery batches, `--grid` for indexed traffic candidates and `--timing` for region diagnostics. Keep solver step, actors, graphics, visibility, mirrors and input fixed. Check screenshots at crossings and in mirrors against matched positions. Retain the original path if the candidate regresses.

The runner writes logs and JSON in `../.build/bench`. It rejects incomplete runs, malformed timing, missed route progress, missing mirror updates and broken beams. Verify route contacts and motion manually for individual pad fixtures. Per-frame records use monotonic loop intervals. Confirm true presentation and GPU time with Instruments. Child CPU and peak RSS include launch activity. The asynchronous trace drops records on contention. Frame text logs can add overhead. Compare tracing on and off, inspect drops, solver backlog, input age and each mirror's maximum gap. Investigate workload imbalance before changing defaults.

**Release criteria pending.** Alternate base and candidate for three ten-minute pairs plus a 45–60 minute active soak. Test 30 and 60 separately. JSON loop targets check average ≥99% cap, p95 ≤1.1 budgets and p99 ≤1.5 budgets. Run validity alone does not certify pacing. Investigate tails, simulation speed, force dropouts, memory growth, thermal transitions and any repeatable regression beyond noise. Do not reduce physics fidelity, traffic or visual coverage to claim a pass.

Use Energy Log or externally synchronized measurements. Supply `--energy-j` only for an integrated measurement covering that exact drive, with instrument and time bounds recorded separately. Check J/min and J/km at equal distance and workload. The 10% saving is a stretch goal. Thermal state alone gives neither watts nor temperature. Missing energy stays unknown.
