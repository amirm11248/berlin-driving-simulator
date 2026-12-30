#pragma once
#include <Ogre.h>
namespace School {
// Published before UpdateActors, immutable until SyncWithSimThread.
struct Obstacle {
    Ogre::Vector3 center,forward;
    float speed,halfLength,halfWidth;
    int id=-1;
};
struct Nearby {
    Obstacle cars[50];
    int count=0;
    int phase=-1;
};
inline Nearby& nearby(){static Nearby obstacles;return obstacles;}
}
