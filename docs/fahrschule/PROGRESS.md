# Fahrschule progress

Implementation through efb6310780a8b7ae27383873c839b9234d7f4f99 on work. Base 0126045fbef884d342d2da03f3b48ec340f07ed2. The handoff documentation follows the implementation. The complete attached masterplan was read before edits.

- 01–03. Added mock and seeded runners, motor ownership and explicit arming, solver windows, HID timing, fault injection and open-loop controls.
- 04 and 10. Added opt-in pacing, scenery batches and traffic index, thermal fallback, timing reports, profile backups and sequential suite. No measured M1 optimization claim.
- 05–07. Added reference compact, contact and hydro diagnostics, grip-limited hold, optional clutch, idle and hill tools, road strip and channel plots. Accord remains default.
- 08–09. Added seat and mirror adjustments, signed observation, German route and drills, parking and hill practice, traffic checks, schematic review and optional audio.
- Portable validation passed. See [validation](VALIDATION.md) for exact evidence, failures corrected, measurement scope and recovery.

**Current blocker.** `tools/fahrschule/validate --mac --soak` exits 1 with `Native suite requires macOS` on this Linux host. Next run the native suite on Apple Silicon with motor disarmed. Fix build or fixture failures before evaluating quality. Then perform the separate [G920 checklist](FFB.md) and driver ratings.

**Open implementation work.** Full physical steering and tyre calibration, matched vehicle tables, advanced traffic perception and occlusion, controlled error families including hidden hazards, roadworks and emergency vehicles, complete scene replay and checkpoint restoration, validated differentiated power tiers, native latency and energy measurements remain open. Weather variants await daytime validation. Three bounded clips preserve high-priority events, nearby traffic and a planar sightline estimate. There is no verified 60 FPS or high-force profile.
