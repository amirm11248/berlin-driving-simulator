#pragma once
#include <cmath>
// Only the vector operations used by TrafficModel. No rendering or device API.
namespace Ogre {
struct Vector3 {
    float x=0,y=0,z=0;
    static const Vector3 UNIT_X,UNIT_Y,UNIT_Z,ZERO;
    Vector3()=default;
    Vector3(float a,float b,float c):x(a),y(b),z(c){}
    Vector3 operator*(float a)const{return {x*a,y*a,z*a};}
    Vector3 operator-()const{return {-x,-y,-z};}
    Vector3 operator+(Vector3 a)const{return {x+a.x,y+a.y,z+a.z};}
    Vector3 operator-(Vector3 a)const{return *this+(-a);}
    void operator+=(Vector3 a){*this=*this+a;}
    void operator-=(Vector3 a){*this=*this-a;}
    float dotProduct(Vector3 a)const{return x*a.x+y*a.y+z*a.z;}
    Vector3 crossProduct(Vector3 a)const{return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x};}
    float squaredLength()const{return dotProduct(*this);}
    float length()const{return std::sqrt(squaredLength());}
    float squaredDistance(Vector3 a)const{return (*this-a).squaredLength();}
    float distance(Vector3 a)const{return (*this-a).length();}
    bool isZeroLength()const{return squaredLength()<1e-12f;}
    void normalise(){float l=length();if(l>0)*this=*this*(1/l);}
};
inline const Vector3 Vector3::UNIT_X{1,0,0},Vector3::UNIT_Y{0,1,0},Vector3::UNIT_Z{0,0,1},Vector3::ZERO{};
}
