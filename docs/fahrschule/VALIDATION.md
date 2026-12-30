# Validation record

Current manual branch evidence is in [Manual validation](MANUAL_VALIDATION.md). The following records describe earlier builds.

## Reproduce

Run from the repository root. Portable checks require Python 3 and a C++17 compiler.

```sh
tools/fahrschule/validate
```

On an Apple Silicon Mac with Xcode tools, Homebrew, Python 3 and network access for dependencies and licensed assets, run the sequential suite while logged into a graphical session.

```sh
tools/fahrschule/validate --mac --soak
```

This builds and tests with automated inputs, without motor arming. Allow several hours. The Mac command stopped at the platform guard on Linux with `Native suite requires macOS`. All native results for this revision remain pending. See [performance](PERFORMANCE.md) for what the paired runs compare. The automated suite schedules separate pairs and soaks at 30 and 60 FPS.

Outputs are sibling files under `../.build/validation/{portable,mac}.json` with per-step logs. Benchmark data goes to `../.build/bench`. Synthetic plots go to `../.build/synthetic-windows.svg`. Preserve these before repeating a label. Failures from the headless district test go to `../.build/district-failures.csv`. The two groups use seeds 421 through 620 with original and remixed initialization.

## Tested state and evidence

Base `0126045fbef884d342d2da03f3b48ec340f07ed2` on local branch work. Tested implementation `dd868471d6f2a370520436fc1f22f610de5dcca2`. Linux x86_64 Debian GCC 14.2, C++17, pthread, Wall, Wextra, Werror, SCHOOL_MOCK. District uses O2 and a minimal headless vector implementation. No Apple SDK, physical G920, M1, calibrated force transducer or driver panel here.

| Check | Earlier result | Current result and evidence |
|---|---|---|
| Portable build | Hardcoded clang++ missing, then 9 original programs passed with c++ | 14 programs including district, plus generator and analysis tests passed, portable |
| District moving traffic | 46 of 200 initial seeded approaches had agent overlap | 0 of same 200 and 0 of 200 remixed, portable |
| District stationary | Earlier Mac measurements in DRIVING.md | 5400 steps, zero reported red entries or pedestrian centre overlaps, portable |
| Timing | No matched portable window baseline | 20/30/60 synthetic relative RMS 0.000025, 36,000 identical scripted control samples per cap, portable |
| Motor loss | No new hardware baseline | Delayed 65 ms download invalidated before PLAY, mock only |
| Audio | Legacy mixer | Seven street voices measured, brake RMS light 123.5 and full 614.1, muted 0.5, Linux loopback |
| Stops and hold | Historical 12 m from about 50 km/h and 4 mm over 70 s | Pending Mac application run |
| Frame pacing | Historical mostly stopped ~28 FPS, p50 35.3 ms, p95 35.4 ms | Active M1 runs pending, energy unknown |
| Torque and feel | Earlier synthetic pulses in DRIVING.md | Physical G920 and driver ratings pending |

The district model compares 48 indexed and full-scan vehicle positions within 0.1 mm at 20 Hz for eight seconds per approach. It checks vehicle swept footprints, red entries, progress below 3 m and pedestrian centre overlap. The initial conflict check stopped too soon after the line. Extending it until trailing clearance resolved those observed overlaps. The player is kinematic and stops before the line. The separate 260 paired safe/unsafe scripted encounters use synthetic trajectories. Neither establishes full native route safety.

The worker injects failed download, PLAY, STOP and destroy calls. Simulated rejection messages are expected. A first emergency chord change incorrectly suppressed later inputs and failed test.cpp's overflow assertion. Restricting suppression to simultaneous presses restored the test. The loopback used Debian OpenAL Soft headers unpacked under /tmp/al. The following extra checks ran during development.

```sh
c++ -std=c++17 -Isource/main/training -I/tmp/al/usr/include tools/fahrschule/audio.cpp -l:libopenal.so.1 -o /tmp/audio
ALSOFT_DRIVERS=null /tmp/audio
for name in windows worker lessons clutch; do
  c++ -std=c++17 -pthread -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -DSCHOOL_MOCK -Isource/main/training "tools/fahrschule/$name.cpp" -o "/tmp/san-$name"
  "/tmp/san-$name"
done
```

ASan and UBSan passed these four programs during development. A race detector and the native application remain untested.

## Sources and migration

The pinned [g920-mac](https://github.com/erikg/g920-mac) revision is `84674afa6722093995b45f1a6609f5133149561f`. Content is `33aaec4ad230ddf9280342887b1ea4ea582fafc9`. The Mac scripts specify Release, arm64, ROR_FAHRSCHULE=ON, OGRE 1.11.6.1 OpenGL, OpenAL Soft 1.24.3, the local OIS recipe and AngelScript 762ab03. See [port build](../../tools/macos/build.sh), [baseline](baseline.md), [asset sources](evidence.md), [physics](PHYSICS.md) and [training references](TRAINING.md).

The interactive root is `~/Library/Application Support/Fahrschule Berlin`. Automation uses `../.build/automation`. Existing `RigsOfRods/drive-v2.txt` fields retain their order. New optional values follow them. The first existing file is copied to .original before replacement through a temporary file. Choose **Restore pre-upgrade preferences** in M, resume, then restart for resolution. The backup reflects previous values and carries no certification. To recover manually, quit, retain a copy of the current file, then copy its .original sibling back if available.

Calibration stays separate in `g920-<version>.txt` under the interactive root. Two devices reporting the same version can share a profile. Reset in memory does not save. Save and use calibration explicitly replaces the selected profile after attempting the first backup. Restore calibration with the app closed using the same backup procedure. Check axes before driving. No armed state is saved.

## Remaining sign-off

- Mac application run — build, check actor geometry, real gearbox and soft-body traces, load/hold and braking tables, all launches, cockpit visibility, mirror freshness, preference recovery and replay.
- Physical G920 — follow [commissioning](FFB.md) separately, with supervision and an accessible cutoff. Test transport rate, sign, expiry and faults before stronger settings.
- Driver-rated — compare return, parking friction, reverse, split grip, texture, oscillation, sound and German task clarity. Keep untested presets off.
- M1 — obtain active base and candidate profiles, presentation and energy data, 30 and 60 results, thermal soak, screenshot comparisons and measured bottleneck attribution. No release or performance claim follows from the portable suite.

## Additional portable results

240 paired scripted district exercises produced zero cautious-path contacts and 240 unsafe-path exposures. In 58 unsafe van approaches the calculated stopping margin at first visibility was negative assuming 0.75 s response and 5 m/s² braking. These use kinematic paths. The original clutch equation matched 2,424 cases. Synthetic wheel geometry tests recovered the specified hub diameter and rear cut-in and rejected incomplete circles. Native geometry, controller activity and actual stopping margins remain unmeasured.
