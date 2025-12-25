#include "Vector.h"

// Vector2 Implementation
Vector2::Vector2() : x(0.0f), y(0.0f) {}

Vector2::Vector2(float x_, float y_) : x(x_), y(y_) {}

Vector2 Vector2::operator+(const Vector2& v) const {
    return Vector2(x + v.x, y + v.y);
}

Vector2 Vector2::operator*(float f) const {
    return Vector2(x * f, y * f);
}

float Vector2::dot(const Vector2& v) const {
    return x * v.x + y * v.y;
}

float Vector2::length() const {
    return sqrt(x * x + y * y);
}

Vector2 Vector2::normalize() const {
    float len = length();
    return len > 0 ? Vector2(x / len, y / len) : Vector2(0, 0);
}

// Vector3 Implementation
Vector3::Vector3() : x(0.0f), y(0.0f), z(0.0f) {}

Vector3::Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

Vector3 Vector3::operator+(const Vector3& v) const {
    return Vector3(x + v.x, y + v.y, z + v.z);
}

Vector3 Vector3::operator-(const Vector3& v) const {
    return Vector3(x - v.x, y - v.y, z - v.z);
}

Vector3 Vector3::operator*(float f) const {
    return Vector3(x * f, y * f, z * f);
}

Vector3 Vector3::normalize() const {
    float len = sqrt(x * x + y * y + z * z);
    return len > 0 ? Vector3(x / len, y / len, z / len) : Vector3(0, 0, 0);
}

