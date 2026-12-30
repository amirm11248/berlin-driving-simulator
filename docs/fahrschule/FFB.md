# G920 input and force safety

**Physical G920 and driver rating pending.** Set strength to zero for input-only checks. Select Arm feedback on resume in M each time after pausing. The driving profile connects only when stopped and centered with positive strength. There is no verified torque scale, expiry guarantee or safe high-strength preset. Calibration, keyboard, automation and timeline review require no motor. Use a securely mounted wheel, clear the rim and spokes, keep motor power accessible and keep bystanders away. Disconnect power immediately if output persists or accelerates unexpectedly.

## Supervised commissioning

1. Quit other wheel software. In M verify steering centre, pedal release, full travel, reversed axes and buttons without motor power. Both paddles or F8 stop output until restart. A Mac may require Fn for F8.
2. With the car parked, set strength near zero before resuming with neutral controls. Opening the pinned driver clears effects and releases spring centering. The M menu reports cumulative successful damper and rack PLAY requests and transport faults. These counters do not measure torque.
3. At the smallest observable setting verify both directions in isolation. Motion resistance must oppose hand speed. Check that stationary, off-centre parking does not pull the wheel farther away. Stop with F8, then confirm explicit rearming is required. Verify the wheel chord independently. Stop on any sign discrepancy.
4. With a cutoff and observer, check pause, lost focus, reset, disconnection, process loss, sleep and reconnect. Verify actual effect expiry with instrumentation, including a stalled host. Confirm zero force through startup, calibration and replay. A stale effect or automatic restart blocks further testing.
5. Only after these pass, compare repeated low-speed left and right circles, return through centre, reverse, unloading, dry and reduced grip, one-wheel seams and common bumps. Log actual command interval, jitter, rejected writes, clipping, oscillation, felt delay and driver ratings separately. Measure rim force at a known radius with a suitable fixture before reporting Nm. Power-cycle to recover the default spring after quitting if necessary.

## Implementation and evidence

[Driver source](https://github.com/erikg/g920-mac/tree/84674afa6722093995b45f1a6609f5133149561f/lib) defines positive HID++ as left. Reports enter Wheel.h on the Cocoa run loop. Stream timestamps callbacks and bounds normalized steering rate to ±4/s. Report age above 50 ms removes the rate cue. Some devices report changes only. Callback time does not establish USB sampling time.

ActorForcesEuler.cpp accumulates 5 ms windows for the selected actor. Rack.h tags generation, actor and tick, averages by elapsed solver time and drops oldest data beyond 12 windows. Feedback.h drains each observation once, then requests at most one update per worker iteration. Target period is 5 ms. Stale input heartbeat or published sample, generation changes and invalid windows inhibit demand. Each constant effect requests 50 ms and explicit PLAY. Epoch checks after download suppress invalidated playback. A PLAY already in flight cannot be recalled. The driver serializes requests and can wait 500 ms per response. Host deadlines cannot guarantee device shutdown.

The driving profile combines mechanical rack load with forward caster return attenuated by lateral slip and differential hub motion. The G920 computes damping from local wheel speed. The symmetric damper reserves a fraction of selected strength based on front contact, damping preference and a parking contribution that fades to zero by 10 km/h. Each damper effect requests 50 ms, with a refresh due 16 ms after playback acknowledgement. The worker omits host velocity damping in this mode. Replay and reference tests still estimate motion resistance in software.

The saved slider defaults to 50% and allows up to 75%. This branch limits live submission to 5% with a 1.5 second startup ramp. No physical torque calibration is implied.

**Portable test.** Worker tests inject a 65 ms transfer delay, resets, stale data and transport errors. The synthetic 20/30/60 sweep measured combined relative RMS 0.000025. The test chart in `../.build/synthetic-windows.svg` uses constructed inputs. The Mac fixture additionally records LINKAGE, CONTACT and WINDOW streams. The work queue, driver transport and wheel have different clocks and latencies. Full end-to-end equivalence, hardware cadence and feel remain pending.
