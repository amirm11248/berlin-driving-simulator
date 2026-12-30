#pragma once
#include <cmath>
namespace School {
// Angles are measured outboard from the rearward centreline. The virtual
// centre camera sits at eye depth and clips the car instead of moving back.
namespace Optics {
constexpr float sideYaw=16, sideFov=23, centerFov=8;
constexpr float sidePitch=9.7f, centerPitch=1.6f;
constexpr float rad=.01745329252f;
inline float vertical(float width,float distance,float aspect){
    return 2*std::atan(width/(2*distance*aspect))/rad;
}
inline float horizontal(float vertical,float aspect){
    return 2*std::atan(std::tan(vertical*rad*.5f)*aspect)/rad;
}
}
}
