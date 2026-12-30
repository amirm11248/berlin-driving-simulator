# Manual validation
Clean manual-realism 733036f34aa6e8dff6690e19dcab4d7dbb28de23, feature/manual-driving-realism. Preserve unrelated work and local packs. Baseline tools/fahrschule/test on arm64 passed (17 PASS lines, window RMS 0.000025, 240 district pairs, 400 moving approaches).
Baseline line references under source/main/training unless indicated.

|Phase|Evidence before changes|Gate|
|---|---|---|
|A/B|Manual.h blocked, SchoolGame.cpp 425–434 use pedal and chassis estimates. gameplay/Engine.cpp 456–518 uses 125% cut, one-step clutch reaction and energy only. Engine.h 114 uses total signed ratio.|manual, clutch, handling mistakes, recovery|
|C|SchoolGame.cpp 663 terrain height, Practice.h 152 travel alone. physics/ActorForcesEuler.cpp 531,1792 brake capacity and hold.|assist, check-hold, stop50|
|D|SchoolGame.cpp 76,672 default zero road mix. Existing physical rack transport and damper documented in FFB.md.|check-audio, worker, windows, check-road|
|E|Manual.h update infers dump from slip. handling.py expects neutral at 9.4 despite SchoolGame.cpp 295 requesting reverse without brake.|handling mistakes, lessons|
|F|SchoolGame.cpp 1316 onward menu. Existing saved road zero readable at 138.|settings round trip, visual checks|
|G|tools/fahrschule/validate sequential shared profile.|portable, Mac, supervised hardware separately|

## Reproduction on the development Mac

Run from the repository root. Automation uses ../.build/automation rather than the driver's preferences. Run native checks sequentially. Scripted school sessions skip HID opening. Keep wheel power disconnected during unattended checks.

```sh
tools/fahrschule/test
tools/fahrschule/validate
bash tools/fahrschule/sanitize-manual
tools/fahrschule/build
tools/fahrschule/handling mistakes auto stop50 circle skid
for mode in gears recovery reverse; do tools/fahrschule/smoke "$mode"; done
python3 tools/fahrschule/technique.py
for check in check-audio check-road check-starts check-hold; do tools/fahrschule/"$check"; done
SCHULE_CAPTURE=1 SCHULE_RAIN=1 tools/fahrschule/smoke gears
tools/fahrschule/validate --mac --soak
python3 tools/fahrschule/manual-report.py
```

Local raw evidence lives in ../.build under the mode name (.log), validation/ and bench/. The technique logs use TRACE for requested controls, SHAFT for completed physics observations, DRIVE for actual and target gears, phase, failure, hub and input rpm, synchro Nm and cumulative J, normalized pressure, temperatures, charge and cut. SUPPORT records validity, signed grade, remaining assist time, filtered acceleration and jerk, lock estimate and starter availability. LESSON records the onset. The instructor export is opt-in. The temporary capture is automation/hof.png. Inspect it before another capture overwrites it.

## Development evidence

Apple M1 MacBookAir10,1, 8 GiB, macOS 27.3 build 26C62 on AC. The isolated renderer reported 2560 × 1536 backing pixels and 15 Hz mirrors in the technique runs. Short runs include startup. The following are simulation observations.

* The original native mistakes assertion failed at 9.403 s. Actual gear was −1, service brake zero, clutch depressed, speed .006 km/h and parking brake set. The corrected test requires that gear and released service brake. The H gate has a separate brake requirement.
* Portable test output increased from 17 to 22 PASS lines. Seeded district, reference generation, benchmark self-tests and transport stress are included. Coupled hub downshift at 750 hub rpm reached 7591.9–7592.1 engine rpm with 812.46–812.47 J synchronizer dissipation across .25, .5 and 1 ms. This uses a 120 kg m² reflected translation fixture, separate from the soft body.
* The sanitizer runner uses ASan and UBSan for the model tests and TSan for feedback transport and worker mocks. An intermittent stationary mock assertion occurred in 4 of 12 instrumented repeats before the rack release fix. The changed worker passed 20 of 20 repeated runs. No hardware commands were issued.
* OpenAL loopback exercised 14 voices, mute and stop, and the 25/50/100 Hz firing components. The intermediate brake hold moved at most .0036 m after 20 s in a 90 s run. Six launchers, three road features and intervention checks passed during development. These are separate from sustained testing.
* Native build c146262 passed normal launch, late clutch, no-gas dump, no-gas bite hold, second gear, high slip and interrupted shift. The early fixture incorrectly described .48 engagement at 800 rpm as flare. The revised fixture revs before engaging. The seven runs produced the observations below. The instructor subsequently excluded high slip from G02.

|Pedal trajectory|Peak km/h|Cumulative slip J|At end|
|---|---:|---:|---|
|First, .26 throttle|7.379|3324|Running|
|Same with late clutch|7.384|3658|C01 stall|
|No gas, dump|1.659|834|C02 stall|
|No gas, bite hold|6.523|2955|Running|
|Second, .26 throttle|3.621|4812|C02 stall|
|High slip|13.299|87325|Running, C04|
|Release during sync|5.846|3231|Running, G09, second never engaged|

No measured matching road car, calibrated steering Nm, human audio rating or physical G920 sign-off is available. Follow [FFB.md](FFB.md) with a secured rig, a supervisor and accessible power cutoff. Verify sign, stop, expiry, focus and USB failure before assessing feel. The screen effects and lamp indications need driver review. The community rig provides no verified engine-dependent pump, rear wiper or rear fog mesh. A physical temperature, wear or pressure calibration would require matched measurements.
