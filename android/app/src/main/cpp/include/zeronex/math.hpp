#pragma once
#include <cmath>
#include <array>

namespace zeronex {

struct Vec2 {
    float x{0.0f}, y{0.0f};
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
};

struct Vec3 {
    float x{0.0f}, y{0.0f}, z{0.0f};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }

    static float dot(const Vec3& a, const Vec3& b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }
    static Vec3 cross(const Vec3& a, const Vec3& b) {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }
    Vec3 normalized() const {
        float len = std::sqrt(x * x + y * y + z * z);
        if (len < 1e-6f) return {0.0f, 0.0f, 0.0f};
        return {x / len, y / len, z / len};
    }
};

struct Color {
    float r{1.0f}, g{1.0f}, b{1.0f}, a{1.0f};
};

struct Mat4 {
    std::array<float, 16> m{};

    static Mat4 identity() {
        Mat4 out{};
        out.m[0] = out.m[5] = out.m[10] = out.m[15] = 1.0f;
        return out;
    }

    static Mat4 multiply(const Mat4& a, const Mat4& b) {
        Mat4 r{};
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                r.m[c * 4 + row] =
                    a.m[0 * 4 + row] * b.m[c * 4 + 0] +
                    a.m[1 * 4 + row] * b.m[c * 4 + 1] +
                    a.m[2 * 4 + row] * b.m[c * 4 + 2] +
                    a.m[3 * 4 + row] * b.m[c * 4 + 3];
            }
        }
        return r;
    }

    static Mat4 trs(const Vec3& pos, const Vec3& rotDeg, const Vec3& scale) {
        constexpr float kDegToRad = 3.1415926535f / 180.0f;
        float rx = rotDeg.x * kDegToRad;
        float ry = rotDeg.y * kDegToRad;
        float rz = rotDeg.z * kDegToRad;

        float cx = std::cos(rx), sx = std::sin(rx);
        float cy = std::cos(ry), sy = std::sin(ry);
        float cz = std::cos(rz), sz = std::sin(rz);

        Mat4 mz = identity();
        mz.m[0] = cz; mz.m[4] = -sz;
        mz.m[1] = sz; mz.m[5] = cz;

        Mat4 my = identity();
        my.m[0] = cy; my.m[8] = sy;
        my.m[2] = -sy; my.m[10] = cy;

        Mat4 mx = identity();
        mx.m[5] = cx; mx.m[9] = -sx;
        mx.m[6] = sx; mx.m[10] = cx;

        Mat4 rot = multiply(mz, multiply(my, mx));
        rot.m[0] *= scale.x; rot.m[1] *= scale.x; rot.m[2] *= scale.x;
        rot.m[4] *= scale.y; rot.m[5] *= scale.y; rot.m[6] *= scale.y;
        rot.m[8] *= scale.z; rot.m[9] *= scale.z; rot.m[10] *= scale.z;

        rot.m[12] = pos.x;
        rot.m[13] = pos.y;
        rot.m[14] = pos.z;
        return rot;
    }

    static Mat4 perspective(float fovDeg, float aspect, float zNear, float zFar) {
        float f = 1.0f / std::tan((fovDeg * 0.5f) * 3.1415926535f / 180.0f);
        Mat4 out{};
        out.m[0] = f / (aspect > 0.01f ? aspect : 1.0f);
        out.m[5] = f;
        out.m[10] = (zFar + zNear) / (zNear - zFar);
        out.m[11] = -1.0f;
        out.m[14] = (2.0f * zFar * zNear) / (zNear - zFar);
        return out;
    }

    static Mat4 look_at(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = (target - eye).normalized();
        Vec3 s = Vec3::cross(f, up).normalized();
        Vec3 u = Vec3::cross(s, f);
        Mat4 out = identity();
        out.m[0] = s.x; out.m[4] = s.y; out.m[8] = s.z;
        out.m[1] = u.x; out.m[5] = u.y; out.m[9] = u.z;
        out.m[2] = -f.x; out.m[6] = -f.y; out.m[10] = -f.z;
        out.m[12] = -Vec3::dot(s, eye);
        out.m[13] = -Vec3::dot(u, eye);
        out.m[14] = Vec3::dot(f, eye);
        return out;
    }
};

} // namespace zeronex
