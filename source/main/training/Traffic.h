#pragma once
#include <Ogre.h>
namespace School {
// Published before UpdateActors, immutable until SyncWithSimThread.
struct Obstacle {
    Ogre::Vector3 center,forward;
    float speed,halfLength,halfWidth;
};
struct Nearby {
    Obstacle cars[50];
    int count=0;
};
inline Nearby& nearby(){static Nearby obstacles;return obstacles;}
}
