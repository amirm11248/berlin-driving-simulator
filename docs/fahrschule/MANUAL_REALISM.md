# Manual driving model v1

The default remains the local Accord. This is a training simulation with provisional dynamics. It cannot certify competence or replace supervised lessons. The original compact fixture uses the single 2022 US Civic Hatchback Sport 2.0 6MT reference in [reference.json](../../tools/fahrschule/reference.json). See [reference calculations](PHYSICS.md) for wheelbase, mass, steering, torque, tyre, gears and brake dimensions. Never apply the compact targets to the Accord.

## Model data and provenance

All rows apply to version 1. Rig values are exact file inputs, with unknown physical error. Estimates lack measured tolerances. The installed accord23.zip hash is pinned by assets.py. No archive or sound recording is included in this branch.

|Application|Quantity and unit|Value|Evidence and uncertainty|
|---|---|---|---|
|Accord|Mass, nominal radius, axle spacing|1178.4 kg, 0.310 m, 2.60 m|Native spawn log and Vehicle.h. Loaded radius unmeasured|
|Accord|Forward, reverse, final|3.181 / 1.842 / 1.250 / 0.937 / 0.711, −3, 4.066|Local accord.truck engine. Internal ratio includes final drive|
|Accord|Peak, idle, shift cue, rotational inertia|170 Nm, 800 rpm, 5500 rpm, 0.05 Nm s/rpm|Rig, engine defaults and spawn. Inertia equivalent 0.477 kg m²|
|Accord|Foot, parking|1800 and 2000 Nm|Rig brake inputs. Axle eligibility follows each wheel definition|
|Compact|Wheel mass, radius, engine inertia|32 kg, .313 m, .025 Nm s/rpm|Generated fixture assumptions. Neither axle loads nor yaw inertia validated|
|Manual|Clutch|205 Nm, free to .12, coupled at .92 engagement|School curve estimate. Sliding reduces capacity up to 4%|
|Manual|Synchro inertia and torque|.009 kg m² and 18 Nm|Assumed small input shaft and finite cone capacity|
|Manual|Stall, cut, resume|430 rpm for 55 ms, 6800 and 6620 rpm|Provisional shared thresholds. No measured Accord redline|
|Manual|Heat capacity and loss|Plate 5200 J/K and 14 W/K, each rotor 3900 and 12 plus wheel speed, starter 570 and 3, coolant 82000 and 45 plus thermostat|Assumed lumped bodies at 20 °C ambient. No measured temperature reference|
|Manual|Battery, starter, charging|50 Ah, 160 A, 20 A|Estimated charge balance. No voltage or alternator curve|
|Weather|Rain grip|.65 × terrain friction|Assumed. Controlled wet strip uses .58. No fluid or aquaplaning model|

## Ownership and energy

SchoolGame consumes the calibrated stream between simulation batches. Paddle requests use the actual gear and a signed hub RPM snapshot. Busy requests are rejected. The H gate needs a new edge after failure and requires brake for reverse. Paddles allow 1 → N → R and R → N → 1 at rest without a service brake interlock. Apply the brake for control. Direction checks consider both chassis and shaft motion.

Engine::UpdateEngine advances Powertrain.h once per physics tick. Unload lasts at least 25 ms. In neutral the free input shaft tracks the engine through an approximate drag law. During sync the cone opposes shaft mismatch with a reduced-inertia impulse limited by capacity after residual drag. Reaction goes through the differential. There is no engine drive through neutral. Engagement requires speed agreement and at least 65 ms overall. Timeout at .75 s leaves neutral after disengagement. Sub-frame button edges are bounded by Stream. An unload or sync interrupted by pause is cancelled. Automatic keeps the existing controller. SCHULE_LEGACY=1 selects the earlier manual powertrain for comparison. SCHULE_STOCK_CLUTCH=1 still selects the generic RoR clutch. These switches do not revert the complete UI.

The clutch transfers a bounded fraction of the matching impulse. The two driven wheel rings use 2 m r². The RoR nodes supply the real load and compliance. No added spring, scripted speed, RPM clamp or camera impulse is used. Static lock is approximate, with a small residual error. Engine reaction uses the previous transmitted impulse and the differential receives total signed torque once. Ideal gear efficiency is assumed. The legacy explicit axle multiplier is bypassed for the new model. Free shaft drag is an approximation without engine back reaction in neutral. Limiter fuel cut is independent of wheel-driven overspeed. Sustained overspeed gradually reduces available torque. Engine contact permits rolling restart at idle. Starting in gear requires clutch and brake. There is a 60 ms crank delay and 8 s continuous duty limit.

Thermal integration uses an implicit linear loss term. Slip power is absolute Nm times rad/s. Wear integrates slip work with additional weight above 200 °C. Plate fade begins at 220 °C and brake fade at 350 °C. Rotor power uses the actual signed wheel brake torque after brake control times angular speed. Pedal demand follows a progressive curve with 12 ms lag. Parking brake and ABS remain part of the wheel solver. No assumed hydraulic assist depletion or engine-dependent steering pump. Support uses all four loaded tyre contact heights, including mesh contacts. A missing wheel, inconsistent side slopes or excessive crossfall invalidates the grade. Hill assist retains applied pressure only, with progressive release on sufficient estimated tractive torque or timeout. Start the lesson after settling for .4 s on at least 2.5% grade with the uphill gear selected. Finish over 3 m uphill along the initial axis with no more than .30 m rollback.

## Controls, feedback and review

Use M for preferences, including Arm feedback on resume. Follow [FFB.md](FFB.md) before powering a wheel. Consent is cleared on pause, loss and shutdown. F8 or both paddles latch the emergency stop. Uncommissioned commands are capped at 5% before ramp scaling. Motor output is disabled during scripted drives.

|Control|Action|
|---|---|
|I / S|Toggle ignition / start|
|Z / J / L|Hazards / left / right|
|N / K / F|Dipped / high / momentary flash|
|W / U / G|Cycle front wipers / wash / demist|
|M → Lights, weather and instruments|Rain, visibility previews, parking and fog switches, belt and optional instruments|
|M → Manual driving review|Inspect events or export drive-v2.txt.manual.csv in the local RigsOfRods profile|

Rain affects terrain tyre grip even when visibility effects are disabled. Night and sun are screen approximations. The overlay cannot reproduce a photometric beam or wet reflections. Rear fog request is panel only. Vehicle lamps depend on rig flares. No verified rear wiper, heated glass, door animation, pressure transducer, fuel sender or seat belt sensor. Oil and battery warnings indicate ignition with engine stopped. Temperatures and battery are estimates. Brake, hill and clutch wear state reset on vehicle reset. Pause freezes integration. Weather resets per vehicle. Appended display and volume preferences load after legacy fields. Existing road zero remains muted.

StreetAudio and Cabin use original procedural OpenAL buffers. Manual mode suppresses the Accord's engine and starter triggers. Successful engagement, rejection, stall and park effects follow transitions. No motor pulse is used for engine roughness. The instructor retains 64 events, simulation timestamps and evidence. Each entry includes up to six seconds of pedal history and four seconds of follow-up. The three priority findings also retain schematic traffic clips. Historical clips show camera opportunity, never gaze. English directions selects the manual review language. Confidence and severity are heuristic. The review does not change physics or subtract points. S03 is inactive without a verified steering assist change.
