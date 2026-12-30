# Vehicle and road model

## Reference data

The default car remains the community Accord. The optional compact uses the [US 2022 Civic Hatchback Sport 2.0 6MT specification](https://www.hondainfocenter.com/2022/Civic-Hatchback/Feature-Guide/Civic-Hatchback-Specifications/). Use the Sport manual column throughout. [reference.json](../../tools/fahrschule/reference.json) separates published inputs from assumptions. `SCHULE_PAD=compact tools/fahrschule/launch` selects a generated Linde derivative with basic bodywork. Treat it as a development rig.

| Quantity | Reference or estimate | Portable evidence | Simulation error and gate |
|---|---|---|---|
| Wheelbase, front/rear track | 2.736, 1.537, 1.565 m, rounded published dimensions | Rig generation checked | Loaded geometry pending |
| Curb weight and front share | 2932 lb, 59.7% | Assumed 75 kg driver gives about 1405 kg | Corner loads and sag pending |
| Tyres | 235/40 R18, assumed rolling radius 0.313 m | Radius used for gearing | Loaded radius and tyre pressure unknown |
| Torque and power | 138 lb ft at 4200 RPM, 158 hp at 6500 RPM | Intermediate torque curve inferred | Matched acceleration pending, ±10% target |
| Steering | 2.21 turns, 11.41 ratio, 38.1 ft curb diameter | 11.61 m converted target | Both turning directions pending, ±5% |
| RPM at 50 km/h | 6329, 3614, 2364, 1779, 1442, 1192 by gear | Calculated from speed × gear × 4.1 × 60 / tyre circumference in SI | Steady run pending, ±2% once radius known |
| Brakes | 11.1 and 10.2 inch discs | No comparable stopping test sourced | Error unknown, ±10% only with matched data |

**Reference data from the asset.** The Accord archive SHA-256 is `981db03e7c3265c200c33e7ec54ec0443be404c99fd6c477a3894ba1eb1130e6`. The front axes use nodes 91/95 and 90/94, rear 103/107 and 102/106. The adapter assumes 2.60 m wheelbase, 0.31 m radius and 39 kg per wheel. First is 3.181 with final drive 4.066. The rig specifies 170 Nm, brake values 1800/2000 and ABS/TC. The school yaw helper affects comparisons. These are simulation settings. The adapter checks filename, counts and approximate hub geometry. Modified mods can still violate node assumptions.

## Drivetrain and contact

Manual pedal depression goes through the engine's inverted clutch convention. Paddles request sequential shifts and cannot teach gate selection. Manual mode uses the school curve, thermal and sliding factors, each rig’s wheel inertia and bounded idle control. SCHULE_LEGACY=1 retains the earlier powertrain. `SCHULE_STOCK_CLUTCH=1` selects the generic RoR clutch for comparison. In Clutch.h the capacity rises smoothly from zero at 0.12 engagement to 205 Nm at 0.92. A step transfers at most 15% of the impulse matching shaft speeds under the estimated inertia. Reverse uses signed gearing. Dissipated joules accumulate as |shaft torque × RPM difference × 2π / 60| × dt. The slip timer needs over 5 Nm and 100 RPM mismatch. [Model v1](MANUAL_REALISM.md) also estimates plate temperature and session wear.

The low-speed correction checks contact support, slope and available wheel braking against gravity and the impulse needed to cancel drift. Each wheel is limited by the lesser of grip and brake torque divided by radius. This remains a numerical aid. Compare foot, parking and optional 1.5 s hill assist separately. The hill exercise now checks the signed support grade and the uphill gear before accepting a start.

Surface.h provides an analytic westbound strip from (500,512), a bypass 5 m north, offset seams, a broad bump, oblique rails, texture, patches and reduced/split grip. The 0.58 factor is provisional. The separate grade fixture covers 0, 3, 6, 10 and 15 percent. Stay on the centre of the grade strip, whose lateral boundary is abrupt.

**Portable tests** cover impulse sign, heat bounds, idle response at 0.25/0.5/1 ms, shift requests, analytic grip and grade checks. **Pending Mac application runs** must measure steady RPM at 30/50/80 in usable gears, launch, stall, restart, downshift, coasting, full-lock circles, suspension travel, slip and combined braking. Repeat five dry and reduced-grip stops per speed. Compare speed at onset, heading, distance, ABS activity, damage and jerk. Reject comparisons across cars or mismatched onset speeds. A passing kinematics calculation gives no measured vehicle error.
