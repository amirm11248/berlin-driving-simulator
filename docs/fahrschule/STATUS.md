# Archived development notes

For the current city, English controls, settings, test commands and limitations, see [Berlin Free Drive](DRIVING.md). The following notes describe earlier builds. Captures remain on the development Mac.

# Free driving on Apple Silicon

Local branch `fahrschule`. Nothing published. The latest request supersedes the teaching milestones. Free driving starts directly with a parked manual Honda Accord. No lesson selection, instructor prompts, grades, progression, routes to follow or history writes. Existing user saves are untouched. Scripted inputs are restricted to developer tests.

## Start

Double-click [Fahrschule.command](../../Fahrschule.command) for the city, [FallRun.command](../../FallRun.command) for the countryside or [Castlegreen.command](../../Castlegreen.command) for the circuit. All use the same local build. The bare RoR bundle opens the ordinary sandbox. The separate profile lives in `~/Library/Application Support/Fahrschule Berlin`. It includes locally installed mods, graphics, settings and wheel calibration. Renaming that directory while closed preserves it for rollback. The original RoR profile is independent.

| Function | Keyboard | G920 profile |
|---|---|---|
| Starter | Hold S | Hold A |
| Clutch | Hold left Shift, release for gradual engagement | Left pedal |
| Throttle and brake | Up and down | Right and middle pedals |
| Steer | Left and right | Wheel |
| Shift up and down | E and Q | Right and left paddles |
| Neutral | X | X |
| Reverse | Hold Y in neutral with clutch and brake | Same |
| Handbrake | P | B |
| Indicators | J and L | LSB and RSB |
| Cockpit or chase | V | View |
| Pause and settings | M | Menu |

Start in neutral. Hold Shift, tap E, release the parking brake with P, apply throttle and release Shift. Engine restart in gear needs clutch above 95% and brake at least 20%. Reverse requires under 0.5 km/h, at least 75% clutch and 20% brake for half a second. The three bars show clutch, brake and throttle from left to right.

Wheel setup is optional. Open M → Lenkrad einrichten. Use Kurzer Lenkweg only for comfortable movement. This changes mapping sensitivity, not physical resistance. Do not force the wheel. Save and select G920, release controls, then resume. Keyboard remains the startup default. The profile uses direct IOHID input and suppresses duplicate OIS G920 acquisition. Focus changes, input overflow or disconnect pause control. Selecting setup or G920 requests a zero-strength spring through the adjacent g920-mac library. Zentrierfeder loesen retries this independently. Close any other wheel effects software first. This clears other effects and leaves centering disabled until power cycle or another app changes it. [Hardware evidence](hardware.txt) covers 4,314 samples from device version 9603 including separate pedal movements, partial steering and buttons. With G920 selected and controls neutral, secure the wheel and clear hands before the optional 40 ms test. Confirm only a short left tug that stops by itself. If uncertain, select FFB aus. F8 stops output. Driving feedback uses the signed steering hydro reaction averaged over the physics batch. Fahrbahn adjusts the extra kick from unequal vertical front hub travel. Contact force gates both signals. Flat surfaces with different artwork alone will feel identical. The conversion to motor strength, damping and speed assistance are tuned estimates, capped at 5% of the command range. Pause requires a new check. Actual torque, expiry and direction on this wheel remain unverified. Full range, reconnect and a human-driven in-game run are unverified.

## Berlin-inspired district

The city is a fictional 1 km square, not street-accurate Berlin. Free roam uses a grid of 49 blocks, four raised central islands with yield approaches, divided streets, marked crossings, curbside parking and three lots. Blue P markers on the optional map indicate parking. Gold circles indicate roundabouts. Two other launchers open the same city at [Kreisverkehr](../../Kreisverkehr.command) or [Parkplatz](../../Parkplatz.command). Use M to hide the map. Both side views and a centre mirror render together, with a larger centre image in reverse. Select V for a chase view. Mirror projection and distances have not been calibrated to a real Accord.

[Ampel.command](../../Ampel.command) starts facing a signal and pedestrian crossing. The 32 traffic cars circulate in both directions around three overlapping loops. The original loop joins (192,192) and (832,832), a north-south loop runs from (320,64) to (704,960), and an east-west loop runs from (64,448) to (960,704). This brings cross traffic and approaches to all four roundabouts. Cars follow predefined paths. They cannot choose arbitrary turns, change lanes or overtake independently.

Five junctions have independent 44-second cycles with red, red plus amber, green, amber, clearance and a protected pedestrian interval. Ten pedestrians use those signals and 28 more walk at marked zebra crossings. New crossings check traffic proximity. Cars respond to active crossings, vehicles ahead, occupied junctions, predicted arrivals from the right and circulating traffic. The player retains control and receives no driving prompts. Pedestrians have no physical impact model. Vehicles use approximate one-way contact with the player. These rules model selected interactions, without a complete road code, emergency behavior, cyclist model or collision guarantee. Architecture and background vehicles are simplified.

ABS and ASR light for 250 ms after brake or drive torque reduction in the player rig. ESC uses filtered front and rear hub velocities to estimate yaw rate, compares it with a capped steering reference, and requests up to 28% per-wheel brake above 7 m/s. Experimental parameters only. Amber indicates intervention, grey indicates inactive. The controlled straight-line emergency stop produced ABS and ASR samples with no ESC. The steering pulse produced six 10 Hz samples with ESC latched. These include lamp persistence. They establish triggering, not effectiveness. Four portable tests include direction, cap, low-speed inhibition and lamp decay. Reproduce the two native runs using SCHULE_PAD=accord tools/fahrschule/smoke abs and swerve.

## Maintenance

- [Baseline](baseline.md) records revisions and Mac build repairs. [Evidence](evidence.md) lists model assumptions and asset provenance. Third-party archives remain unmodified outside Git. Do not redistribute.
- Build with `tools/fahrschule/build`. The repaired OIS recipe uses the isolated Conan home. Each launcher validates SHA-256 for the installed assets. Fresh installs may download approximately 1.7 GB of community packs plus sky and asphalt. This Mac already has the selected assets locally.
- Run `tools/fahrschule/test` for synthetic HID, selector, mock effect guard and clutch checks. Run `tools/fahrschule/smoke free`, `right`, `recovery` or `gears` sequentially. Native tests use a separate home and write logs and CSV files in the sibling .build directory. SCHULE_CAPTURE=1 captures an actual frame. SCHULE_PAD=linde selects the older reference rig and isolated test pad. No player scoring is linked to test tolerances.
- Remaining work includes sustained thermal and frame pacing measurements, full-map inspection of stripe alignment and collision surfaces, high-speed handling, mirror calibration and physical wheel validation. Only the city has traffic. The renderer uses an approximate contact shadow and mirror overlays. Legacy optional particles and sky scripts still log parser warnings. The global Accord fallback material is missing, but the exterior mesh and cockpit use dedicated textures. The five-speed vehicle is a game mod without real vehicle correlation.

## Previous Fall Run verification, 2026-12-29

The M1 build succeeded. The executable is Mach-O arm64 and deep strict ad-hoc signature verification passed. Three portable test binaries passed before the city update. Both views below come from the game with the installed community car, Fall Run, two active mirror passes in forward cockpit view, photographic sky, replacement asphalt, and fixed-function fallback for terrain materials. The final Fall Run log no longer lists unsupported material techniques.

- Cockpit frame and external camera frame. The window requests 1440 × 900 with FSAA 4. Captures are 2880 × 1736 pixels.
- The 22-second scripted first-gear drive reached 7.112 km/h, stopped 0.721 m before a virtual 15 m benchmark and idled at 800 rpm. The application frame interval after the first two seconds was 16.7 ms at the median and 95th percentile. This is a short low-speed measurement at a 60 FPS cap, with no traffic.
- A separate 24% right steering pulse for 1.4 seconds ended 1.998 m right of the initial axis and stopped. The control direction test uses synthetic input. Full range and physical steering effort remain unmeasured.
- Recovery test produced one stall while in first under brake, neutral restart and final stop 0.730 m short of the virtual reference. No broken beams were reported at 10 Hz during the free, right or recovery runs. The separate gearbox test rejected insufficient clutch and simultaneous paddles, then achieved N → 1 → 2 → 3 → 2 → 1 → N → R → N.

## Initial native city verification

Final arm64 bundle and deep signature check passed. The city drive ran for 22 simulated seconds with a 7.058 km/h peak, 0.663 m final benchmark gap, no stall, and median and p95 application frame times of 16.7 ms after startup. Roundabout and parking starts passed stationary shift sequences including reverse. These tests do not establish complete parking, overtaking, roundabout traversal, sustained performance or wheel control. Next checks should cover those maneuvers and contact response. All changes remain local.


## Signal and pedestrian regression

Run `tools/fahrschule/test` for five portable suites. Use `SCHULE_TRAFFIC_TEST=1 tools/fahrschule/smoke gears` for a deterministic 5,400-step check at 30 Hz, with the player stationary. The test advances the same AI logic without rendering intermediate states. It counts stop-line entries on red or red plus amber, green entries, completed crossings, pedestrian centre points inside AI vehicle footprints and frames with yield decisions. The counters do not check vehicle-to-vehicle impacts or human driving. A separate normal-speed launch verifies the intersection view.

A crash at the signal spawn was traced with LLDB to a nearby vehicle array that was accumulating entries across frames. Each update now publishes a bounded fresh snapshot. An initial simulation also detected one late red entry. Latching a decision to stop through amber resolved that case.

Final arm64 bundle verification passed, including strict code signature, five portable suites, stationary gear selection, normal signal view and the 22-second city drive. The three-minute traffic simulation logged 24 green stop-line entries, zero red or red-plus-amber entries, 265 completed pedestrian crossings, zero pedestrian centre overlaps with AI cars, 2,105 junction yield observations and 389 roundabout yield observations. Yield counts include repeated simulation steps. This is one scripted scenario, not validation of comprehensive right-of-way compliance.
