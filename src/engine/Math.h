#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

constexpr float PI = 3.14159265358979f;

struct Vec2 {
    float x = 0, y = 0;
    Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2 operator/(float s) const { return {x / s, y / s}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
    Vec2& operator*=(float s) { x *= s; y *= s; return *this; }
    float length() const { return std::sqrt(x * x + y * y); }
    Vec2 normalized() const { float l = length(); return l > 1e-5f ? Vec2{x / l, y / l} : Vec2{0, 0}; }
};
inline float dist(Vec2 a, Vec2 b) { return (a - b).length(); }

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    bool contains(Vec2 p) const { return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h; }
    bool overlaps(const Rect& o) const { return x < o.x + o.w && x + w > o.x && y < o.y + o.h && y + h > o.y; }
    Vec2 center() const { return {x + w * 0.5f, y + h * 0.5f}; }
};

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    constexpr Color() = default;
    constexpr Color(float r_, float g_, float b_, float a_ = 1.f) : r(r_), g(g_), b(b_), a(a_) {}
    static constexpr Color hex(uint32_t rgb, float a = 1.f) {
        return {((rgb >> 16) & 0xFF) / 255.f, ((rgb >> 8) & 0xFF) / 255.f, (rgb & 0xFF) / 255.f, a};
    }
    Color withAlpha(float na) const { return {r, g, b, na}; }
    Color darker(float f = 0.75f) const { return {r * f, g * f, b * f, a}; }
    Color lighter(float f = 0.25f) const { return {r + (1 - r) * f, g + (1 - g) * f, b + (1 - b) * f, a}; }
    Color lerpTo(Color o, float t) const { return {r + (o.r - r) * t, g + (o.g - g) * t, b + (o.b - b) * t, a + (o.a - a) * t}; }
};

inline float clampf(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline Vec2 lerpv(Vec2 a, Vec2 b, float t) { return {lerpf(a.x, b.x, t), lerpf(a.y, b.y, t)}; }
inline Color lerpc(Color a, Color b, float t) {
    return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}
inline float easeOutBack(float t) {
    const float c1 = 1.70158f, c3 = c1 + 1;
    return 1 + c3 * std::pow(t - 1, 3.f) + c1 * std::pow(t - 1, 2.f);
}

// Shared random source. Seeded once at startup; tests may reseed.
class Rng {
public:
    static std::mt19937& engine() { static std::mt19937 e{std::random_device{}()}; return e; }
    static int range(int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(engine()); }  // inclusive
    static float rangef(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(engine()); }
    static bool chance(float p) { return rangef(0, 1) < p; }
    template <class T> static const T& pick(const std::vector<T>& v) { return v[range(0, (int)v.size() - 1)]; }
    template <class T> static void shuffle(std::vector<T>& v) { std::shuffle(v.begin(), v.end(), engine()); }
};
