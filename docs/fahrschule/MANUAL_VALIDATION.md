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
