# Berlin Free Drive

Open any launcher to start in the same free-roam city. You can drive from every start to every other location. The map points north. Blue P markers show lots and the underground garage on the east side. The four gold rings are roundabouts. The tram tracks run east to west on the second road from the south. The older German launcher names still work.

| Start | Practice |
| --- | --- |
| Berlin Free Drive | Start a manual car, join traffic, follow the bus corridor and watch for people crossing |
| Traffic Lights | Stop before the line, wait through red and amber, turn and check for bikes |
| Stop Sign | Approach a priority road on the eastern side of the district |
| Roundabout | Yield at entry and signal before leaving |
| Tram Crossing | Check both directions before crossing the tracks |
| Parallel Parking | Reverse between parked cars on a narrow 30 km/h street |
| Parking Lot | Reverse into a marked bay and drive out again |
| Underground Garage | Back into a bay between pillars, then practice a hill start on the exit ramp |

## Controls

| Action | Keyboard | G920 |
| --- | --- | --- |
| Start | Hold S | Hold A |
| Clutch | Left Shift, gradual release | Left pedal |
| Accelerate and brake | Up and Down, Space for full brake | Right and middle pedals |
| Steer | Left and Right | Wheel |
| Shift up and down | E and Q | Right and left paddles |
| Neutral | X | X |
| Reverse | Hold Y in neutral with clutch and brake for half a second at rest | Same |
| Parking brake | P | B |
| Indicators | J and L, tap again to cancel | LSB and RSB |
| Rear parking camera | Hold B | D-pad down |
| Shoulder checks | Hold A or D in the cockpit | D-pad left or right |
| Cockpit and chase view | V | View |
| Settings | M | Menu |

The three input bars show clutch, brake and accelerator. Start in neutral with the brake applied. For first gear hold the clutch, tap E and release P. Add throttle and ease off the clutch. If stalled, select neutral and restart. In gear the starter requires the clutch fully depressed and the brake applied.

The settings menu saves driving preferences on resume in the separate Fahrschule Berlin profile under Library/Application Support. Choose a mirror refresh rate, seat height, field of view, keyboard steering rate, brake and indicator volume, map and warnings. Reduce mirror refresh or turn mirrors off if frame times rise. Full range maps the G920 input span to 450 degrees each way on the cockpit wheel. The steering linkage is still the community car's model. Select short travel during calibration for a smaller comfortable range.

**Wheel safety.** Secure the wheel, release all controls and keep hands clear of the optional movement test. Do not force the wheel past resistance. Select Calibrate wheel, follow the pedal and steering steps and save. Calibration requests release of the centering spring and can clear other effects. It can remain off until a power cycle. Enable driving feedback only if the optional pulse briefly moves left and then stops. F8 stops feedback. Actual torque and direction require verification with your own hardware.

## What the simulator checks

A top banner stays visible for five seconds of driving time. Additional detections are suppressed while it is visible. The checks cover selected speed limits, red and red-plus-amber crossings, stop lines, close cyclist passes, pedestrian conflicts, buses displaying hazards, tram conflicts, priority conflicts, turns, roundabout exits, a one-way segment and a no-stopping street.

Practice with an instructor. These checks are approximate. There is no exam scoring, gaze tracking or certification. The simulator cannot determine every legal exception or judge whether every maneuver is safe. For instance, the bus check uses 7 km/h as a simulation threshold for walking speed. Signals are sampled around junctions, parking is ungraded and paths are scripted. Trams shuttle on parallel tracks. AI cannot plan arbitrary turns or resolve every blockage. Only the player's car has full soft-body physics.

Roads use 3.0, 3.25 and 3.5 metre travel lanes, with additional space for medians and roadside parking. The tighter marked bays are 5.15 m apart. The actual space between vehicles varies. The road widths reflect a range of Berlin designs, including [Pankow's street planning example](https://www.berlin.de/ba-pankow/politik-und-verwaltung/bezirksamt/beschluesse-des-bezirksamts/2021/13-04-2021-sicherer-radverkehr-als-planungsziel-fuer-den-umbau-der-friedrich-engels-strasse.pdf#page=3). Streets and sign placements are fictional.

Relevant German road rules include [speed](https://www.gesetze-im-internet.de/stvo_2013/__3.html), [passing and cyclist clearance](https://www.gesetze-im-internet.de/stvo_2013/__5.html), [priority and roundabouts](https://www.gesetze-im-internet.de/stvo_2013/__8.html), [turns and reversing](https://www.gesetze-im-internet.de/stvo_2013/__9.html), [public transport](https://www.gesetze-im-internet.de/stvo_2013/__20.html), [pedestrian crossings](https://www.gesetze-im-internet.de/stvo_2013/__26.html) and [signals](https://www.gesetze-im-internet.de/stvo_2013/__37.html).

## Development

Run `tools/fahrschule/test` for portable checks. After building, run `tools/fahrschule/check-city` for native captures, the 180-second traffic simulation, gear sequence, stop and OpenAL checks. Run `tools/fahrschule/smoke left`, `right` and `recovery` separately. For the emergency stop and stability tests use `SCHULE_PAD=accord tools/fahrschule/smoke abs` and repeat with `swerve`. Native tests share a separate automation home, so run them sequentially. Results stay in the sibling .build directory.

The sign atlas is included. To regenerate it, run tools/fahrschule/signs.py with Python and Pillow on macOS. See [asset provenance](evidence.md) and [upstream revisions](baseline.md). Third-party mod archives and local captures are excluded from this repository.

## Local test coverage

Run `tools/fahrschule/check-audio` after building to render the two synthesized cabin effects into an OpenAL Soft loopback device. It checks that harder braking increases the output, that a stationary car has no brake effect, that the indicator produces a click and that muting suppresses both effects. This does not test the speakers, headphones or system volume.

Run `tools/fahrschule/check-starts` separately to open the other six launchers with a stationary sequence of manual shifts. The captures and logs are written outside the checkout alongside the city test results.

On the development M1, the 5,400-step stationary traffic check recorded 19 green signal entries, no red or red-plus-amber entries, 327 completed pedestrian crossings and no sampled pedestrian overlaps with the road vehicles. Counts include the same people crossing repeatedly. This test does not check tram collisions, every car-to-car encounter or player behavior.

The straight emergency stop on the isolated pad reached 35.5 km/h and returned to rest with ABS activity. The swerve run registered ESC intervention. Both steering pulses displaced the car in the expected direction. Stall recovery and neutral, reverse and forward gear selection passed. Keyboard and wheel inputs in these scenarios were scripted. The physical wheel was only read at rest. The Accord pack still logs a fallback for its global material and old mesh versions. The game uses dedicated meshes and textures for the dashboard and body.
