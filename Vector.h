#ifndef VECTOR_H
#define VECTOR_H

#include <cmath>

// Vector classes for 2D and 3D mathematics
class Vector2 {
public:
    float x, y;
    
    Vector2();
    Vector2(float x_, float y_);
    
    Vector2 operator+(const Vector2& v) const;
    Vector2 operator*(float f) const;
    
    float dot(const Vector2& v) const;
    float length() const;
    Vector2 normalize() const;
};

class Vector3 {
public:
    float x, y, z;
    
    Vector3();
    Vector3(float x_, float y_, float z_);
    
    Vector3 operator+(const Vector3& v) const;
    Vector3 operator-(const Vector3& v) const;
    Vector3 operator*(float f) const;
    
    Vector3 normalize() const;
};

#endif // VECTOR_H

