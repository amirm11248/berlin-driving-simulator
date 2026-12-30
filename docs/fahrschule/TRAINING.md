# Practice in the Berlin district

**Training scope.** Fictional streets and selected rules support practice with an instructor. No exam certification or gaze measurement is available. The program cannot judge every sign, exception or safe gap. Only the player's vehicle has full soft-body dynamics.

## Plan a drive

1. Set seat height and fore/aft position in M. Enter visible image width and eye distance in cm. Apply monitor geometry converts horizontal 2 atan(width / (2 × distance)) to OGRE vertical FOV using viewport aspect. Fine-tune the three mirror yaw and pitch offsets. Hold R or D-pad up to look back from the seat. B or D-pad down selects the parking camera. A/D or D-pad left/right turns the view toward a shoulder.
2. Free drive leaves exercises off. Optional warnings can be muted. For the six-waypoint route start from Berlin Free Drive, select Geführte Fahrt and optionally English directions. Prüfungsfahrt hides the warning banner. Follow the same route independently. Instructions can be suppressed during close encounters.
3. For Einzelaufgabe stop near a suitable location, select the task, press start and resume. Try moving off, right turn, left turn, priority from the right, STOP, roundabout, lane change, narrow passage and bus stop. These prompts use your current position. Distance or heading can end a drill before a legal decision has been fully observed.
4. Use Exercise for reverse corner, parallel, forward or reverse bay, turn around, emergency braking or hill start. Select a bay or leave −1 for any. For hill starts stop on an incline, select the uphill gear, wait at least .4 s before starting the exercise, hold the parking brake, find the bite, release smoothly, then repeat without assist. Compare rollback. Use a clear straight for the 30 km/h brake cue. The simulator thresholds are teaching aids.
5. Park and open Auswertung und Wiederholung. Review up to three prioritized German messages, then repeat from a safe stop. Verlauf löschen clears the RAM history. Select Zeigen for each finding. A 420-frame ring supplies roughly ten seconds before the mark. Each of the top three clips also collects five seconds afterwards when available. Driver, overhead and exterior projections are schematic. Slow playback runs at half speed with driving paused and force stopped. Retry starts here, without restoring traffic or soft-body state.

A signed camera look expires after three seconds or a tracked hazard change. Unknown observation does not establish that the driver failed to look. The 2D estimate tests the target centre against the camera angle and intervening vehicle rectangles. Scenery, mirror visibility, head position and real gaze remain uncertain. Moving cyclist, reversing car, blind spot and A-pillar coverage require Mac cockpit review.

## Instructor prompts and sources

German federal StVO text checked against the links below during this implementation. Recheck amendments and local signs before teaching. These are abbreviated prompts.

| Situation | Practice question and applicable text |
|---|---|
| Leaving a property or crossing a lowered kerb | Who could be endangered before you join the road? Signal and exclude danger under [§10](https://www.gesetze-im-internet.de/stvo_2013/__10.html). |
| Junction or roundabout | Check priority signs and traffic from the right. At a signed 205/215 entry yield to circulating traffic and do not signal entry. Signal the exit. [§8](https://www.gesetze-im-internet.de/stvo_2013/__8.html), [§9](https://www.gesetze-im-internet.de/stvo_2013/__9.html) |
| Turn or reverse | Recheck a cycle path after an obstruction. Let parallel cyclists through when turning and give special consideration to pedestrians. Exclude danger when reversing or turning around. [§9](https://www.gesetze-im-internet.de/stvo_2013/__9.html) |
| Passing | Allow at least 1.5 m in town or 2 m outside town when overtaking a cyclist by motor vehicle, subject to statutory exceptions. Wait if space is inadequate. [§5](https://www.gesetze-im-internet.de/stvo_2013/__5.html) |
| Obstacle | Check opposing traffic, signs 208/308 and traffic behind before pulling out. [§6](https://www.gesetze-im-internet.de/stvo_2013/__6.html) |
| Bus with hazards | Do not overtake a qualifying bus approaching a stop. When stopped, pass only at walking pace and without endangering passengers. This includes oncoming traffic on the same carriageway. [§20](https://www.gesetze-im-internet.de/stvo_2013/__20.html) |
| Crossing and lights | Allow visible crossing intent at zebra crossings. Rail vehicles are excepted from that specific obligation. Red with amber remains stop. Check the distinct requirements for a green arrow plate. [§26](https://www.gesetze-im-internet.de/stvo_2013/__26.html), [§37](https://www.gesetze-im-internet.de/stvo_2013/__37.html) |

**Portable evidence.** The district tests run the traffic model with a vector shim and silent renderer. Eight short approaches stop before the line. The separate 260 synthetic crossing cases exercise both safe and unsafe choices. These checks do not cover every junction path, actor perception, sight line, unavoidable hazard, emergency vehicle, work zone or adverse weather. Driver interpretation and legal review remain pending.
