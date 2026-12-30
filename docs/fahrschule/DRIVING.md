# Berlin Free Drive

Open **Berlin Free Drive.command** in the repository folder. City launchers start in the same free-roam district. FallRun and Castlegreen open separate maps. You can drive from every start to every other location. The map points north. Blue P markers show lots and the underground garage on the east side. The four gold rings are roundabouts. The tram tracks run east to west on the second road from the south. The older German launcher names still work.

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

See [Manual driving](MANUAL_REALISM.md) for drivetrain assumptions, weather, event replay and export.

## Controls

| Action | Keyboard | G920 |
| --- | --- | --- |
| Start | Hold S | Hold A |
| Clutch | Left Shift, gradual release | Left pedal |
| Accelerate and brake | Up and Down, Space for full brake | Right and middle pedals |
| Steer | Left and Right | Wheel |
| Shift up and down | E and Q | Right and left paddles |
| Neutral | X | X |
| Reverse | Q from neutral at rest | Left paddle from neutral at rest. Release accelerator and hold clutch in manual mode. |
| Parking brake | P | B |
| Indicators | J and L, tap again to cancel | LSB and RSB |
| Look back from the seat | Hold R | D-pad up |
| Rear parking camera | Hold B | D-pad down |
| Shoulder checks | Hold A or D in the cockpit | D-pad left or right |
| Cockpit and chase view | V | View |
| Horn | H | H on keyboard |
| Ignition / hazards | I / Z | Keyboard |
| Dipped / high / flash | N / K / F | Keyboard |
| Wipers / wash / demist | W / U / G | Keyboard |
| Stop force feedback | F8 | F8 on keyboard |
| Settings | M | Menu |

The three input bars show clutch, brake and accelerator. Start in neutral with the brake applied. For first gear hold the clutch, tap E and release P. Add throttle and ease off the clutch. If stalled, select neutral and restart. In gear the starter requires the clutch fully depressed and the brake applied.

**Automatic.** Select Automatic transmission in M. Start the engine in neutral. At rest with the accelerator released, tap the left paddle (Q) for D → N → R or the right paddle (E) for R → N → D. X is optional for neutral. This mode operates the clutch and shifts the same gearbox automatically. Manual mode preserves clutch control and stalling.

**H-pattern.** In manual mode, enable the shifter only with a Driving Force lever attached to the G920. Press the clutch pedal before changing gates. Reverse requires the brake at rest. The decoder recognises six forward positions and reverse, but the car can select only its own ratios. Disable the option to restore the paddles.

**Power.** Start at 1280 × 800, 2× antialiasing and 30 FPS. In M, open Graphics and power. Manual and Diagnostic respect the selected cap. Cool and Balanced both request 30. Cool also limits distant upper facade textures after relaunch. Smooth requests 60 and is experimental. Auto cap fallback can reduce 60 to 30. Critical thermal pressure pauses driving. Changes to resolution take effect after resuming and relaunching. See [performance](PERFORMANCE.md).

**Practice.** Open M while stopped. Choose an exercise, select Start / retry exercise and resume. Stop for 1.4 seconds to see a result. Choose Free drive and Clear exercise to dismiss it. The exercises use view buttons as a proxy for checking surroundings.

| Exercise | What counts |
| --- | --- |
| Reverse right | Back around a right corner, check your view, keep the peak at or below 9 km/h and finish within 1 m of the kerb. |
| Parallel | Reverse, finish within 6 degrees of the kerb and leave at most 52 cm. |
| Forward bay | Enter forward and finish with the entire estimated footprint inside the lines. The far row of each surface lot is angled. |
| Turn around | Check the view and signal. Avoid junctions, the tram corridor, the one-way segment and divided lanes. |
| Reverse bay | Enter backwards, keep the corners clear of neighbouring spaces and finish inside one bay. |
| Hill start | Stop for at least 0.4 s on the ramp with the uphill gear engaged before selecting the exercise. Move over 3 m with at most 30 cm rollback. Try with the parking brake first. Optional Berganfahrhilfe holds briefly. |
| Emergency stop | Reach 30 km/h on a clear straight. Wait for the cue, then brake fully. The score uses time to first pedal movement and maximum braking. Deceleration is also tracked. |

For a longer drive, select Geführte Fahrt or Prüfungsfahrt in M at Berlin Free Drive. For one task, choose Einzelaufgabe near a suitable location. Stop and open Auswertung und Wiederholung for the timeline. See [training](TRAINING.md).

Contact during a scored attempt counts against it. Kerb clearance assumes the local street grid. The scorer cannot verify every driveway or see a real head movement. Its timing thresholds are practice targets.

The settings menu saves driving preferences on resume in the separate Fahrschule Berlin profile under Library/Application Support. Choose seat height, field of view, keyboard steering rate, brake and indicator volume, map and warnings. Turn mirrors off if frame times rise. Full range maps the G920 input span to 450 degrees each way on the cockpit wheel. The steering linkage is still the community car's model. Select short travel during calibration for a smaller comfortable range.

**G920 setup.** Secure the wheel and close other wheel software first. A saved calibration selects the G920 automatically. Otherwise open M, choose Calibrate wheel and follow the steering and pedal prompts. Stop turning if you feel resistance. Center the wheel and release the pedals before resuming. Arming motor output releases existing effects and can leave the centering spring off until a power cycle.

**Force feedback is disarmed at launch.** Input works without motor output. Use Arm feedback on resume in M. The saved strength slider alone cannot start the motor. Read [wheel safety and recovery](FFB.md) before any supervised test. Keep power within reach. F8 or the selected wheel emergency chord disarms. The initial command ceiling is 5% even with a higher slider setting. Do not enable stronger commands before physical sign, stop and expiry checks.

Use **Restore pre-upgrade preferences** in M if a backup exists. **Restore driving defaults** resets driving options and disarms. Neither action restores pedal calibration. See [validation and migration](VALIDATION.md).

## What the simulator checks

A top banner stays visible for five seconds of driving time. Up to twelve other distinct warnings wait their turn. The checks cover selected speed limits, red and red-plus-amber crossings, stop lines, close cyclist passes, pedestrian conflicts, buses displaying hazards, tram conflicts, priority conflicts, turns, roundabout exits, a one-way segment and a no-stopping street.

Practice with an instructor. These checks are approximate. There is no exam scoring, gaze tracking or certification. The simulator cannot determine every legal exception or judge whether every maneuver is safe. For instance, the bus check uses 7 km/h as a simulation threshold for walking speed. Signals are sampled around junctions, parking uses a rectangular approximation of the car and traffic follows a limited set of routes. Trams shuttle on parallel tracks. AI cannot plan arbitrary turns or resolve every blockage. Only the player's car has full soft-body physics.

Roads use 3.0, 3.25 and 3.5 metre travel lanes, with additional space for medians and roadside parking. The tighter marked bays are 5.15 m apart. The actual space between vehicles varies. The road widths reflect a range of Berlin designs, including [Pankow's street planning example](https://www.berlin.de/ba-pankow/politik-und-verwaltung/bezirksamt/beschluesse-des-bezirksamts/2021/13-04-2021-sicherer-radverkehr-als-planungsziel-fuer-den-umbau-der-friedrich-engels-strasse.pdf#page=3). Streets and sign placements are fictional.

Relevant German road rules include [speed](https://www.gesetze-im-internet.de/stvo_2013/__3.html), [passing and cyclist clearance](https://www.gesetze-im-internet.de/stvo_2013/__5.html), [priority and roundabouts](https://www.gesetze-im-internet.de/stvo_2013/__8.html), [turns and reversing](https://www.gesetze-im-internet.de/stvo_2013/__9.html), [public transport](https://www.gesetze-im-internet.de/stvo_2013/__20.html), [pedestrian crossings](https://www.gesetze-im-internet.de/stvo_2013/__26.html) and [signals](https://www.gesetze-im-internet.de/stvo_2013/__37.html).

## Places to try

The free-drive start faces west. A shallow pothole lies in that lane before the first light. The green arrow plates at that junction apply to eastbound and westbound approaches. Come to a full stop before the line and yield before turning right on red. A rolling stop or continuing straight triggers a warning.

The cobbled stretch on the third east-west street from the north has a 7 km/h practice limit between the walking-zone signs. On the north edge, traffic moves around a delivery van near Parallel Parking. The garage has staggered walls either side of the starting point. The time-limited 30 section uses the Mac’s local weekday and hour. Bicycle street, local access and environmental signs are scenery without full enforcement.

## Development

Run `tools/fahrschule/validate` for portable checks or `tools/fahrschule/validate --mac --soak` on an Apple Silicon Mac. Read [validation](VALIDATION.md) and [vehicle assumptions](PHYSICS.md) first. After building, run `tools/fahrschule/check-city` for native captures, the 180-second traffic simulation, gear sequence, stop and OpenAL checks. Run `tools/fahrschule/smoke left`, `right` and `recovery` separately. For the emergency stop and stability tests use `SCHULE_PAD=accord tools/fahrschule/smoke abs` and repeat with `swerve`. Native tests share a separate automation home, so run them sequentially. Results stay in the sibling .build directory.

The sign atlas is included. To regenerate it, run tools/fahrschule/signs.py with Python and Pillow on macOS. See [asset provenance](evidence.md) and [upstream revisions](baseline.md). Third-party mod archives and local captures are excluded from this repository.

## Local test coverage

Run `tools/fahrschule/check-audio` after building to render the cabin and street effects into an OpenAL Soft loopback device. It also samples the horn, impact, car and tram voices. It checks that harder braking increases the output, that a stationary car has no brake effect, that the indicator produces a click and that muting suppresses both effects. This does not test the speakers, headphones or system volume.

Run `tools/fahrschule/check-starts` separately to open the other six launchers with a stationary sequence of manual shifts. The captures and logs are written outside the checkout alongside the city test results.

## Historical measurements before this revision

These observations come from earlier builds. The revised application has no M1 or physical wheel sign-off yet.

On the development M1, the 5,400-step stationary traffic check recorded 20 green signal entries, no red or red-plus-amber entries, 327 completed pedestrian crossings and no sampled pedestrian overlaps with the road vehicles. Counts include the same people crossing repeatedly. This test does not check tram collisions, every car-to-car encounter or player behavior.

Run `tools/fahrschule/handling mistakes auto stop50 circle skid` for the clear test pad and `tools/fahrschule/check-road` for the three road features. Separate physical tests used short G920 pulses with a motion cutoff. Do not leave a free-spinning wheel where anyone can touch it.

Full braking from about 50 km/h took 12.0 m after pedal application. The outer front tyre swept about 11.1 m in a full-lock circle. The steering sweep approached 0.83 g by speed times yaw rate and then saturated as steering increased. The reference [Civic EX test](https://www.caranddriver.com/reviews/a15101602/2016-honda-civic-20l-cvt-test-review/) reported 0.84 g on a skidpad. These are different manoeuvres and different cars. No real Accord data was recorded.

The mirror test checks nominal horizontal road coverage against the near and far exterior targets in [UN Regulation 46, Class III](https://eur-lex.europa.eu/eli/reg/2014/46/oj/eng/pdf#page=24). It does not measure glass curvature, driver eye position or occlusion on a physical car. Use the shoulder views to check blind spots.

### Historical local test notes

- The G920 accepted short positive and negative commands and returned to idle. At the same gain, simulated front slip reduced motor demand from about 4,350 to 1,600. Movement fell from 50–82 encoder counts to 0–2. The test used the physical wheel with synthetic load and slip inputs.
- The measured peak hub speeds over the rails, cobbles and pothole were 0.18, 0.09 and 0.19 m/s. Replaying brief samples produced different commands but no measurable movement of the resting wheel. Tactile feedback in the hands remains unverified.
- Three dry stops took 12.00, 11.97 and 11.93 m. The car sustained no broken beams on the clear pad. A separate garage impact triggered the crash sound and stalled the car.
- The synthetic gearbox sequence rejected clutchless selection, stalled in third with the brake on, blocked an in-gear restart with the clutch up and restarted after disengagement. That older test used the brake. The current paddle test selects reverse at rest without the service brake. The automatic test reached third, braked to rest and kept running.
- The traffic simulation sampled 20 green entries, no red entries and no vehicle overlaps with pedestrian centre points. This test ran with a stationary player. The exercises use synthetic positions for scoring tests, including a failed attempt after contact.
- The audio mixer produced separate measurable outputs for horn, impact, brake, indicator, traffic and tram. The in-game sound engine also reported active engine playback. Actual speaker balance and realism were not rated.
- Reopening the test profile restored 32% feedback strength, 0.41 texture, 0.16 damping, a 1024 × 640 window, 290 m visibility and 12 FPS mirrors. These were test settings only.
- A ten-minute city run on the M1 with the 30 FPS cap, live traffic and 15 FPS mirrors recorded 299 nominal macOS thermal samples, 17,185 frames and no broken beams. Frame intervals after startup were 35.3 ms at the median and 35.4 ms at the 95th percentile, about 28 FPS. Three exceeded 50 ms. This run preceded the final brake-hold changes. The car drove briefly, then stayed on the brake for most of the test. It does not predict temperatures during hours of active driving.

Run `tools/fahrschule/check-hold` for a 90-second city drive and stop with the clutch down and the service brake held. It compares bumper position over the last 70 seconds, checks the parking brake is off and fails if the displacement reaches 2 cm. For the longer test use `SCHULE_TEST=endurance SCHULE_POS="1086.35 2 1054" SCHULE_ROT=90 SCHULE_AUDIO=1 tools/fahrschule/launch` and capture stderr. Tests share a separate profile and should be run sequentially.

In the same 20–90 s measurement window, peak bumper movement fell from 75.5 mm to 4 mm after the brake-hold correction. The final 90-second test returned 46 nominal thermal readings. The correction removes small shared horizontal and rotational velocities from grounded nodes when the brakes are applied and the engine is disengaged or off. This is a numerical approximation to static friction.

## Controlled district starts

Use Lieferwagen.command for the hidden pedestrian, Baustelle.command for oncoming traffic at the barriers and Blaulicht.command for a crossing vehicle with blue lights only. Each isolates one encounter from ordinary traffic. In M choose Vom Startpunkt wiederholen to retry from the original spawn. Set SCHULE_SEED to vary the other actor’s pace and response delay.
