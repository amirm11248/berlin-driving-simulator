# Fahrschule progress

See the [manual implementation](MANUAL_REALISM.md) and [current validation](MANUAL_VALIDATION.md).

## Historical Linux handoff

Implementation through dd868471d6f2a370520436fc1f22f610de5dcca2 on work. Base 0126045fbef884d342d2da03f3b48ec340f07ed2. The handoff documentation follows the implementation. The complete attached masterplan was read before edits.

- 01–03. Added mock and seeded runners, motor ownership and explicit arming, solver windows, HID timing, fault injection and open-loop controls.
- 04 and 10. Added opt-in pacing, scenery batches and traffic index, thermal fallback, timing reports, profile backups and sequential suite. No measured M1 optimization claim.
- 05–07. Added reference compact, contact and hydro diagnostics, grip-limited hold, original school clutch with telemetry, idle and hill tools, road strip and channel plots. Accord remains default.
- 08–09. Added seat and mirror adjustments, signed observation, German route and drills, parking and hill practice, traffic checks, schematic review and optional audio.
- Portable validation passed. See [validation](VALIDATION.md) for exact evidence, failures corrected, measurement scope and recovery.

**Historical blocker.** `tools/fahrschule/validate --mac --soak` exits 1 with `Native suite requires macOS` on this Linux host. Next run the native suite on Apple Silicon with motor disarmed. Fix build or fixture failures before evaluating quality. Then perform the separate [G920 checklist](FFB.md) and driver ratings.

**Open implementation work.** Full physical steering and tyre calibration, matched vehicle tables, district-wide perception and occlusion, complete scene replay and checkpoint restoration, validated differentiated power tiers, native latency and energy measurements remain open. Weather variants await daytime validation. Three bounded clips preserve high-priority events, nearby traffic and a planar sightline estimate. There is no verified 60 FPS or high-force profile.

Final software checks passed on Linux. Three seeded district exercises, automatic facade tiers, original clutch equivalence and wheel-path analysis are included. Native Apple and wheel sign-off remains pending.
