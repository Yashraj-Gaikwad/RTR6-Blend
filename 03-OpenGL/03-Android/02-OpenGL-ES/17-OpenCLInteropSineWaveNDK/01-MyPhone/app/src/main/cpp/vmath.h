// vmath.h - Vector and Matrix Math Library for OpenGL
// Simplified version for Android NDK

#ifndef __VMATH_H__
#define __VMATH_H__

#include <cmath>
#include <cstring>

namespace vmath {

// Constants
const float PI = 3.14159265358979323846f;

// ==================== vec3 ====================
struct vec3 {
    float x, y, z;
    
    vec3() : x(0.0f), y(0.0f), z(0.0f) {}
    vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

// ==================== vec4 ====================
struct vec4 {
    float x, y, z, w;
    
    vec4() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
    vec4(float _x, float _y, float _z, float _w) : x(_x), y(_y), z(_z), w(_w) {}
};

// ==================== mat4 ====================
struct mat4 {
    float m[16];  // Column-major order (OpenGL standard)
    
    mat4() {
        memset(m, 0, sizeof(m));
    }
    
    // Identity matrix
    static mat4 identity() {
        mat4 result;
        result.m[0] = 1.0f;
        result.m[5] = 1.0f;
        result.m[10] = 1.0f;
        result.m[15] = 1.0f;
        return result;
    }
    
    // Matrix multiplication (column-major order for OpenGL)
    mat4 operator*(const mat4& other) const {
        mat4 result;
        
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.m[j * 4 + i] = 
                    m[0 * 4 + i] * other.m[j * 4 + 0] +
                    m[1 * 4 + i] * other.m[j * 4 + 1] +
                    m[2 * 4 + i] * other.m[j * 4 + 2] +
                    m[3 * 4 + i] * other.m[j * 4 + 3];
            }
        }
        
        return result;
    }
    
    // Implicit conversion to float* for OpenGL
    operator float*() {
        return m;
    }
    
    operator const float*() const {
        return m;
    }
};

// ==================== Matrix Operations ====================

// Translation matrix
inline mat4 translate(float x, float y, float z) {
    mat4 result = mat4::identity();
    result.m[12] = x;
    result.m[13] = y;
    result.m[14] = z;
    return result;
}

// Rotation matrix around X-axis
inline mat4 rotate_x(float angle_degrees) {
    float angle_radians = angle_degrees * PI / 180.0f;
    float c = cosf(angle_radians);
    float s = sinf(angle_radians);
    
    mat4 result = mat4::identity();
    result.m[5] = c;
    result.m[6] = s;
    result.m[9] = -s;
    result.m[10] = c;
    return result;
}

// Rotation matrix around Y-axis
inline mat4 rotate_y(float angle_degrees) {
    float angle_radians = angle_degrees * PI / 180.0f;
    float c = cosf(angle_radians);
    float s = sinf(angle_radians);
    
    mat4 result = mat4::identity();
    result.m[0] = c;
    result.m[2] = -s;
    result.m[8] = s;
    result.m[10] = c;
    return result;
}

// Rotation matrix around Z-axis
inline mat4 rotate_z(float angle_degrees) {
    float angle_radians = angle_degrees * PI / 180.0f;
    float c = cosf(angle_radians);
    float s = sinf(angle_radians);
    
    mat4 result = mat4::identity();
    result.m[0] = c;
    result.m[1] = s;
    result.m[4] = -s;
    result.m[5] = c;
    return result;
}

// Scale matrix
inline mat4 scale(float x, float y, float z) {
    mat4 result = mat4::identity();
    result.m[0] = x;
    result.m[5] = y;
    result.m[10] = z;
    return result;
}

// Perspective projection matrix
inline mat4 perspective(float fov_degrees, float aspect, float near_plane, float far_plane) {
    float fov_radians = fov_degrees * PI / 180.0f;
    float f = 1.0f / tanf(fov_radians / 2.0f);
    
    mat4 result;
    result.m[0] = f / aspect;
    result.m[5] = f;
    result.m[10] = (far_plane + near_plane) / (near_plane - far_plane);
    result.m[11] = -1.0f;
    result.m[14] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
    result.m[15] = 0.0f;
    
    return result;
}

// Orthographic projection matrix
inline mat4 ortho(float left, float right, float bottom, float top, float near_plane, float far_plane) {
    mat4 result = mat4::identity();
    
    result.m[0] = 2.0f / (right - left);
    result.m[5] = 2.0f / (top - bottom);
    result.m[10] = -2.0f / (far_plane - near_plane);
    result.m[12] = -(right + left) / (right - left);
    result.m[13] = -(top + bottom) / (top - bottom);
    result.m[14] = -(far_plane + near_plane) / (far_plane - near_plane);
    
    return result;
}

// LookAt matrix (view matrix)
inline mat4 lookat(vec3 eye, vec3 center, vec3 up) {
    // Calculate forward vector
    vec3 f;
    f.x = center.x - eye.x;
    f.y = center.y - eye.y;
    f.z = center.z - eye.z;
    
    // Normalize forward
    float length = sqrtf(f.x * f.x + f.y * f.y + f.z * f.z);
    f.x /= length;
    f.y /= length;
    f.z /= length;
    
    // Calculate right vector (cross product of forward and up)
    vec3 s;
    s.x = f.y * up.z - f.z * up.y;
    s.y = f.z * up.x - f.x * up.z;
    s.z = f.x * up.y - f.y * up.x;
    
    // Normalize right
    length = sqrtf(s.x * s.x + s.y * s.y + s.z * s.z);
    s.x /= length;
    s.y /= length;
    s.z /= length;
    
    // Calculate up vector (cross product of right and forward)
    vec3 u;
    u.x = s.y * f.z - s.z * f.y;
    u.y = s.z * f.x - s.x * f.z;
    u.z = s.x * f.y - s.y * f.x;
    
    mat4 result = mat4::identity();
    
    result.m[0] = s.x;
    result.m[4] = s.y;
    result.m[8] = s.z;
    
    result.m[1] = u.x;
    result.m[5] = u.y;
    result.m[9] = u.z;
    
    result.m[2] = -f.x;
    result.m[6] = -f.y;
    result.m[10] = -f.z;
    
    result.m[12] = -(s.x * eye.x + s.y * eye.y + s.z * eye.z);
    result.m[13] = -(u.x * eye.x + u.y * eye.y + u.z * eye.z);
    result.m[14] = (f.x * eye.x + f.y * eye.y + f.z * eye.z);
    
    return result;
}

} // namespace vmath

#endif // __VMATH_H__
