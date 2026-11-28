#include "game/Scenery.h"
#include <algorithm>
#include <cmath>

void DepthList::flush() {
    std::sort(items_.begin(), items_.end(), [](const Item& a, const Item& b) {
        return a.y != b.y ? a.y < b.y : a.order < b.order;
    });
    for (auto& i : items_) i.fn();
    items_.clear();
}

namespace Scenery {

float hash01(int i, int salt) {
    uint32_t h = (uint32_t)i * 2654435761u ^ (uint32_t)(salt + 1) * 2246822519u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return (h & 0xFFFFFF) / 16777216.f;
}

namespace {
const Color kShade(0.12f, 0.06f, 0.16f, 1);  // cool purple shadow tint
Color shade(float a) { return kShade.withAlpha(a); }
Color light(float a) { return Color(1, 0.98f, 0.9f, a); }
}  // namespace

void sky(Renderer& r, const Rect& a, float time) {
    r.rectGradient(a, Color::hex(0x6FBFF2), Color::hex(0xD4EEFB));
    // Sun with a soft glow
    Vec2 sun{a.x + a.w - 170, a.y + 95};
    r.radial(sun, 150, 150, Color::hex(0xFFF4C2, 0.55f), Color::hex(0xFFF4C2, 0));
    r.circle(sun, 46, Color::hex(0xFFE88A));
    r.circle(sun, 38, Color::hex(0xFFF2B3));
    for (int i = 0; i < 5; ++i) {
        float x = std::fmod(i * 310.f + time * (6 + i * 2.5f), a.w + 300) - 150;
        cloud(r, {a.x + x, a.y + 55 + (i % 3) * 42}, 0.7f + (i % 3) * 0.22f);
    }
}

void cloud(Renderer& r, Vec2 c, float s) {
    Color base = Color::hex(0xEEF3FA), top = Color::hex(0xFFFFFF);
    r.roundRect({c.x - 52 * s, c.y - 2 * s, 104 * s, 30 * s}, 15 * s, base);
    r.circle({c.x - 30 * s, c.y + 6 * s}, 22 * s, base);
    r.circle({c.x + 32 * s, c.y + 4 * s}, 24 * s, base);
    r.circle({c.x, c.y - 6 * s}, 30 * s, base);
    // Sunlit tops
    r.circle({c.x - 32 * s, c.y + 2 * s}, 18 * s, top);
    r.circle({c.x - 3 * s, c.y - 10 * s}, 26 * s, top);
    r.circle({c.x + 30 * s, c.y}, 19 * s, top);
}

void tree(Renderer& r, Vec2 b, float s, float time) {
    float sway = std::sin(time * 1.3f + b.x * 0.01f) * 2 * s;
    r.softShadow({b.x + 6 * s, b.y}, 58 * s, 15 * s, 0.32f);
    r.beginOutline({b.x - 90 * s, b.y - 175 * s, 180 * s, 190 * s});
    // Trunk with root flare and a shaded side
    Color bark = Color::hex(0x8A5A3C);
    r.quad({b.x - 16 * s, b.y + 2 * s}, {b.x + 16 * s, b.y + 2 * s}, {b.x + 9 * s, b.y - 20 * s}, {b.x - 9 * s, b.y - 20 * s}, bark);
    r.roundRect({b.x - 9 * s, b.y - 70 * s, 18 * s, 72 * s}, 6 * s, bark);
    r.rect({b.x + 2 * s, b.y - 68 * s, 6 * s, 68 * s}, bark.darker(0.8f));
    r.line({b.x - 3 * s, b.y - 40 * s}, {b.x - 4 * s, b.y - 25 * s}, 1.5f * s, bark.darker(0.7f));
    // Canopy: dark back clusters, mid tone, sunlit front
    Color g0 = Color::hex(0x3E8A4C), g1 = Color::hex(0x56A85A), g2 = Color::hex(0x74C068), g3 = Color::hex(0x9AD883);
    Vec2 cc{b.x + sway, b.y - 108 * s};
    const Vec2 back[] = {{-44, 18}, {44, 16}, {-20, -36}, {24, -38}, {0, 26}};
    for (Vec2 o : back) r.circle(cc + o * s, 32 * s, g0);
    const Vec2 mid[] = {{-36, 6}, {36, 4}, {-12, -30}, {18, -26}, {0, 12}};
    for (Vec2 o : mid) r.circle(cc + o * s, 28 * s, g1);
    const Vec2 front[] = {{-24, -10}, {8, -32}, {-30, -2}};
    for (Vec2 o : front) r.circle(cc + o * s, 20 * s, g2);
    r.circle(cc + Vec2{-18, -24} * s, 11 * s, g3);
    r.circle(cc + Vec2{6, -40} * s, 8 * s, g3);
    // Leaf flecks
    for (int i = 0; i < 14; ++i) {
        Vec2 p = cc + Vec2{(hash01(i, 3) - 0.5f) * 110, (hash01(i, 4) - 0.5f) * 80} * s;
        r.ellipse(p, 3.5f * s, 2.2f * s, (i % 3 == 0 ? g3 : g0).withAlpha(0.8f));
    }
    r.endOutline(Color::hex(0x24331F, 0.75f), 2.2f);
}

void bush(Renderer& r, Vec2 c, float s, float shake) {
    float dx = std::sin(shake * 40) * 3 * std::min(1.f, shake * 4);
    Color g0 = Color::hex(0x3E8A4C), g = Color::hex(0x55A658), g2 = Color::hex(0x72BE69), g3 = Color::hex(0x98D683);
    r.softShadow({c.x, c.y + 2}, 48 * s, 12 * s, 0.3f);
    r.beginOutline({c.x - 60 * s, c.y - 70 * s, 120 * s, 80 * s});
    r.circle({c.x - 24 * s + dx, c.y - 14 * s}, 22 * s, g0);
    r.circle({c.x + 24 * s + dx, c.y - 14 * s}, 22 * s, g0);
    r.circle({c.x - 20 * s + dx, c.y - 20 * s}, 20 * s, g);
    r.circle({c.x + 20 * s + dx, c.y - 20 * s}, 20 * s, g);
    r.circle({c.x + dx, c.y - 30 * s}, 26 * s, g);
    r.circle({c.x - 6 * s + dx, c.y - 36 * s}, 17 * s, g2);
    r.circle({c.x - 12 * s + dx, c.y - 42 * s}, 7 * s, g3);
    for (int i = 0; i < 5; ++i) {
        Vec2 p{c.x + dx + (hash01(i, 11) - 0.5f) * 70 * s, c.y - 10 * s - hash01(i, 12) * 40 * s};
        r.circle(p, 2.4f * s, i % 2 ? Color::hex(0xFF8FB1) : Color::hex(0xFFFFFF));
    }
    r.endOutline(Color::hex(0x24331F, 0.75f), 2.f);
}

void grass(Renderer& r, const Rect& a, float time) {
    r.rectGradient(a, Color::hex(0x92D274), Color::hex(0x7DC163));
    // Big soft patches of darker and lighter grass
    r.pattern(Pattern::Noise, a, {420, 420}, Color(0.15f, 0.35f, 0.1f, 0.22f));
    r.pattern(Pattern::Noise, a, {300, 300}, Color(1, 1, 0.75f, 0.14f), {137, 59});
    r.pattern(Pattern::Speckle, a, {256, 256}, Color(0.2f, 0.42f, 0.15f, 0.5f));
    // Tufts of blades
    int n = (int)(a.w * a.h / 5200);
    for (int i = 0; i < n; ++i) {
        float x = a.x + hash01(i, 1) * a.w, y = a.y + 6 + hash01(i, 2) * (a.h - 6);
        float sw = std::sin(time * 2 + i) * 1.2f;
        Color dk = Color::hex(0x5FA651), lt = Color::hex(0xA7DE88);
        r.triangle({x - 4, y}, {x - 1, y}, {x - 5 + sw, y - 8}, dk);
        r.triangle({x - 1.5f, y}, {x + 1.5f, y}, {x + sw, y - 11}, dk);
        r.triangle({x + 1, y}, {x + 4, y}, {x + 5 + sw, y - 7}, lt);
    }
    // Clover clumps and tiny flowers
    for (int i = 0; i < n / 6; ++i) {
        float x = a.x + hash01(i, 5) * a.w, y = a.y + 10 + hash01(i, 6) * (a.h - 12);
        if (i % 3 == 0) {
            Color c = i % 2 ? Color::hex(0xFFFFFF) : Color::hex(0xFFE36E);
            for (int k = 0; k < 4; ++k) r.circle({x + std::cos(k * PI / 2) * 2.2f, y + std::sin(k * PI / 2) * 2.2f}, 1.8f, c);
            r.circle({x, y}, 1.2f, Color::hex(0xF2A93B));
        } else {
            Color c = Color::hex(0x6CB45A);
            r.circle({x - 2.5f, y}, 2.6f, c);
            r.circle({x + 2.5f, y}, 2.6f, c);
            r.circle({x, y - 2.5f}, 2.6f, c);
        }
    }
}

void dirt(Renderer& r, const Rect& rc, float radius) {
    r.roundRect({rc.x - 3, rc.y - 2, rc.w + 6, rc.h + 6}, radius + 3, Color::hex(0x6FA756, 0.6f));  // worn edge
    r.roundRectGradient(rc, radius, Color::hex(0xE2B47E), Color::hex(0xD5A26C));
    r.pattern(Pattern::Noise, rc, {260, 260}, Color(0.5f, 0.3f, 0.15f, 0.22f));
    r.pattern(Pattern::Noise, rc, {180, 180}, Color(1, 0.95f, 0.8f, 0.18f), {40, 90});
    r.pattern(Pattern::Speckle, rc, {200, 200}, Color(0.45f, 0.3f, 0.2f, 0.7f));
    for (int i = 0; i < (int)(rc.w * rc.h / 9000); ++i) {
        Vec2 p{rc.x + 10 + hash01(i, 21) * (rc.w - 20), rc.y + 10 + hash01(i, 22) * (rc.h - 20)};
        r.ellipse({p.x, p.y + 1}, 3.5f, 2.2f, Color::hex(0xA9825C));
        r.ellipse(p, 3, 2, Color::hex(0xCDB49A));
    }
}

void brickWall(Renderer& r, const Rect& a, Color brick, float bh) {
    Color mortar = brick.lighter(0.45f);
    r.rect(a, mortar);
    float bw = bh * 2.3f;
    int rows = (int)std::ceil(a.h / bh);
    r.setClip(a);
    for (int row = 0; row < rows; ++row) {
        float y = a.y + row * bh;
        float off = (row % 2) * bw * 0.5f;
        for (int k = -1; k * bw < a.w + bw; ++k) {
            float x = a.x + k * bw + off;
            float v = hash01(row * 97 + k, 9);
            Color c = v < 0.3f ? brick.darker(0.92f) : v > 0.85f ? brick.lighter(0.06f) : brick;
            r.rect({x + 1.5f, y + 1.5f, bw - 3, bh - 3}, c);
            r.rect({x + 1.5f, y + 1.5f, bw - 3, 2}, c.lighter(0.12f));
            r.rect({x + 1.5f, y + bh - 3.5f, bw - 3, 2}, c.darker(0.88f));
        }
    }
    r.clearClip();
    r.pattern(Pattern::Noise, a, {220, 220}, Color(0.3f, 0.1f, 0.05f, 0.15f));
}

void woodFloor(Renderer& r, const Rect& a, Color wood, float ph) {
    int rows = (int)std::ceil(a.h / ph);
    r.setClip(a);
    for (int row = 0; row < rows; ++row) {
        float y = a.y + row * ph;
        float len = 260 + hash01(row, 31) * 120, off = hash01(row, 32) * len;
        for (int k = -1; k * len < a.w + len; ++k) {
            float x = a.x + k * len - off;
            float v = hash01(row * 53 + k, 33);
            Color c = v < 0.33f ? wood.darker(0.94f) : v > 0.75f ? wood.lighter(0.05f) : wood;
            r.rect({x, y, len, ph}, c);
            r.rect({x, y, 2, ph}, wood.darker(0.72f));  // butt joint
        }
        r.rect({a.x, y, a.w, 2}, wood.darker(0.7f));       // seam
        r.rect({a.x, y + 2, a.w, 1.5f}, wood.lighter(0.12f));  // bevel highlight
    }
    r.clearClip();
    r.pattern(Pattern::Grain, a, {520, ph * 3.2f}, Color(0.35f, 0.18f, 0.05f, 0.22f));
    r.pattern(Pattern::Noise, a, {500, 500}, Color(0.3f, 0.15f, 0.05f, 0.1f));
}

void tileFloor(Renderer& r, const Rect& a, Color ca, Color cb, float t, Vec2 origin) {
    // Tiles are anchored to `origin` (world space), so the floor scrolls with a
    // camera transform without shimmering. Tiles are cut to the area by hand
    // because clip rects ignore transforms.
    r.rect(a, ca);
    int i0 = (int)std::floor((a.x - origin.x) / t), i1 = (int)std::ceil((a.x + a.w - origin.x) / t);
    int j0 = (int)std::floor((a.y - origin.y) / t), j1 = (int)std::ceil((a.y + a.h - origin.y) / t);
    Color grout = ca.darker(0.86f);
    for (int j = j0; j < j1; ++j)
        for (int i = i0; i < i1; ++i) {
            float x0 = std::max(a.x, origin.x + i * t), x1 = std::min(a.x + a.w, origin.x + (i + 1) * t);
            float y0 = std::max(a.y, origin.y + j * t), y1 = std::min(a.y + a.h, origin.y + (j + 1) * t);
            if (x1 <= x0 || y1 <= y0) continue;
            Color c = ((i + j) & 1) ? cb : ca;
            float v = hash01(i * 7919 + j, 71);
            if (v < 0.25f) c = c.darker(0.97f);
            r.rect({x0, y0, x1 - x0, y1 - y0}, c);
            r.rect({x0, y0, x1 - x0, std::min(1.5f, y1 - y0)}, grout);
            r.rect({x0, y0, std::min(1.5f, x1 - x0), y1 - y0}, grout);
            r.rect({x0 + 1.5f, y0 + 1.5f, std::max(0.f, x1 - x0 - 3), std::min(1.5f, y1 - y0)}, Color(1, 1, 1, 0.25f));
        }
    r.pattern(Pattern::Speckle, a, {180, 180}, Color(0.3f, 0.25f, 0.3f, 0.35f), origin);
    r.pattern(Pattern::Noise, a, {400, 400}, Color(0.3f, 0.2f, 0.3f, 0.08f), origin);
}

void window(Renderer& r, const Rect& w, float time, Color curtain, bool curtains) {
    Color frame = Color::hex(0xFFF9EF), frameDk = Color::hex(0xD9CBB5);
    // Deep frame
    r.roundRect({w.x - 12, w.y - 12, w.w + 24, w.h + 24}, 4, frameDk);
    r.roundRect({w.x - 10, w.y - 12, w.w + 20, w.h + 18}, 4, frame);
    // Outside view
    r.setClip(w);
    r.rectGradient(w, Color::hex(0x7CC7F2), Color::hex(0xCDEEFF));
    cloud(r, {w.x + 50 + std::fmod(time * 4, w.w + 80) - 40, w.y + 30}, 0.45f);
    for (int i = 0; i < 6; ++i) r.circle({w.x + i * 38.f, w.y + w.h * 0.72f}, 22, Color::hex(0x5FAE62));
    r.rect({w.x, w.y + w.h * 0.78f, w.w, w.h * 0.3f}, Color::hex(0x8FD07A));
    // Glass glare
    r.quad({w.x + w.w * 0.15f, w.y}, {w.x + w.w * 0.32f, w.y}, {w.x + w.w * 0.12f, w.y + w.h}, {w.x - w.w * 0.05f, w.y + w.h},
           Color(1, 1, 1, 0.16f));
    r.quad({w.x + w.w * 0.38f, w.y}, {w.x + w.w * 0.43f, w.y}, {w.x + w.w * 0.23f, w.y + w.h}, {w.x + w.w * 0.18f, w.y + w.h},
           Color(1, 1, 1, 0.12f));
    r.clearClip();
    // Inner frame shadow and mullions
    r.rect({w.x, w.y, w.w, 5}, shade(0.18f));
    r.rect({w.x + w.w / 2 - 4, w.y, 8, w.h}, frame);
    r.rect({w.x, w.y + w.h / 2 - 4, w.w, 8}, frame);
    r.rect({w.x + w.w / 2 + 2, w.y, 2, w.h}, frameDk);
    // Sill
    r.roundRect({w.x - 20, w.y + w.h + 4, w.w + 40, 12}, 3, frame);
    r.rect({w.x - 18, w.y + w.h + 14, w.w + 36, 4}, frameDk);
    r.rect({w.x - 18, w.y + w.h + 18, w.w + 36, 6}, shade(0.12f));
    if (!curtains) return;
    // Gathered curtains with folds, plus a rod
    for (int side = -1; side <= 1; side += 2) {
        float x0 = side < 0 ? w.x - 26 : w.x + w.w - 14;
        float cw = 40;
        Rect cr{x0, w.y - 14, cw, w.h + 30};
        r.roundRectGradient(cr, 8, curtain.lighter(0.1f), curtain.darker(0.9f));
        for (int k = 0; k < 4; ++k) r.rect({cr.x + 6 + k * 9.f, cr.y + 4, 3, cr.h - 10}, curtain.darker(0.82f).withAlpha(0.7f));
        r.roundRect({cr.x - 2, cr.y + cr.h * 0.55f, cw + 4, 7}, 3, curtain.darker(0.7f));  // tie-back
    }
    r.roundRect({w.x - 40, w.y - 22, w.w + 80, 8}, 4, Color::hex(0xB98A5E));
    r.circle({w.x - 40, w.y - 18}, 6, Color::hex(0xB98A5E));
    r.circle({w.x + w.w + 40, w.y - 18}, 6, Color::hex(0xB98A5E));
}

void sunbeams(Renderer& r, const Rect& f, const Rect& t, float time, float strength) {
    float flick = 1 + 0.08f * std::sin(time * 0.7f);
    Color c0 = Color::hex(0xFFF1C4, strength * flick), c1 = Color::hex(0xFFF1C4, 0);
    for (int i = 0; i < 3; ++i) {
        float u0 = i / 3.f + 0.03f, u1 = (i + 1) / 3.f - 0.06f;
        Vec2 a{f.x + f.w * u0, f.y + f.h}, b{f.x + f.w * u1, f.y + f.h};
        Vec2 c{t.x + t.w * u1, t.y + t.h}, d{t.x + t.w * u0, t.y + t.h};
        r.triangle3(a, b, c, c0, c0, c1);
        r.triangle3(a, c, d, c0, c1, c1);
    }
    // Warm patch where the light lands
    r.radial({t.x + t.w * 0.5f, t.y + t.h * 0.85f}, t.w * 0.6f, t.h * 0.3f, Color::hex(0xFFF1C4, strength * 0.9f),
             Color::hex(0xFFF1C4, 0));
}

void pottedPlant(Renderer& r, Vec2 b, float s, float time) {
    r.softShadow({b.x, b.y}, 24 * s, 7 * s, 0.3f);
    r.beginOutline({b.x - 50 * s, b.y - 110 * s, 100 * s, 115 * s});
    Color leaf = Color::hex(0x4F9F58), leafLt = Color::hex(0x7CC46C);
    float sway = std::sin(time * 1.1f + b.x) * 2;
    for (int i = 0; i < 7; ++i) {
        float ang = -PI / 2 + (i - 3) * 0.38f;
        float len = (58 - std::abs(i - 3) * 6) * s;
        Vec2 tip{b.x + std::cos(ang) * len + sway * (i - 3) * 0.3f, b.y - 36 * s + std::sin(ang) * len};
        Vec2 root{b.x, b.y - 34 * s};
        Vec2 mid = lerpv(root, tip, 0.55f);
        Vec2 n = Vec2{-(tip.y - root.y), tip.x - root.x}.normalized() * (9 * s);
        r.triangle(root, mid + n, tip, i % 2 ? leaf : leafLt);
        r.triangle(root, tip, mid - n, i % 2 ? leaf.darker(0.85f) : leaf);
    }
    Color pot = Color::hex(0xD9774F);
    r.quad({b.x - 22 * s, b.y - 36 * s}, {b.x + 22 * s, b.y - 36 * s}, {b.x + 16 * s, b.y}, {b.x - 16 * s, b.y}, pot);
    r.rect({b.x + 6 * s, b.y - 34 * s, 9 * s, 33 * s}, pot.darker(0.85f));
    r.roundRect({b.x - 25 * s, b.y - 42 * s, 50 * s, 10 * s}, 3 * s, pot.lighter(0.1f));
    r.endOutline(kOutline, 2.f);
}

void rug(Renderer& r, const Rect& rc, Color main, Color border) {
    r.roundRect({rc.x + 4, rc.y + 6, rc.w, rc.h}, rc.h * 0.3f, shade(0.12f));
    r.roundRect(rc, rc.h * 0.3f, border);
    Rect in{rc.x + 14, rc.y + 10, rc.w - 28, rc.h - 20};
    r.roundRect(in, in.h * 0.3f, main);
    Rect in2{in.x + 14, in.y + 9, in.w - 28, in.h - 18};
    r.roundRectOutline(in2, in2.h * 0.3f, 3, border.withAlpha(0.6f));
    r.pattern(Pattern::Noise, rc, {120, 120}, Color(0.2f, 0.1f, 0.2f, 0.1f));
    // Fringe
    for (float x = rc.x + 30; x < rc.x + rc.w - 30; x += 9) {
        r.rect({x, rc.y - 5, 2, 6}, border.lighter(0.4f));
        r.rect({x, rc.y + rc.h - 1, 2, 6}, border.lighter(0.4f));
    }
}

void corkBoard(Renderer& r, const Rect& rc) {
    r.rect({rc.x + 4, rc.y + 6, rc.w, rc.h}, shade(0.15f));
    r.rect(rc, Color::hex(0xA77A52));
    Rect in{rc.x + 6, rc.y + 6, rc.w - 12, rc.h - 12};
    r.rect(in, Color::hex(0xD9A86C));
    r.pattern(Pattern::Speckle, in, {90, 90}, Color(0.45f, 0.25f, 0.1f, 0.8f));
    r.pattern(Pattern::Noise, in, {100, 100}, Color(0.5f, 0.3f, 0.1f, 0.15f));
    static const uint32_t papers[] = {0xFFF7A8, 0xBDE8FF, 0xFFC7DC, 0xC8F0C0, 0xFFFFFF};
    float x = in.x + 8;
    for (int i = 0; x < in.x + in.w - 30; ++i) {
        float w = 30 + hash01(i, 41) * 16, h = in.h - 18 - hash01(i, 42) * 12;
        float y = in.y + 6 + hash01(i, 43) * 6;
        Color p = Color::hex(papers[i % 5]);
        r.rect({x + 2, y + 3, w, h}, shade(0.15f));
        r.rect({x, y, w, h}, p);
        for (int l = 0; l < 3; ++l) r.rect({x + 5, y + 10 + l * 7.f, w - 10, 2}, Color(0.4f, 0.4f, 0.55f, 0.35f));
        r.circle({x + w / 2, y + 3}, 3, i % 2 ? Color::hex(0xE5484D) : Color::hex(0x5B8DEF));
        x += w + 8;
    }
}

void schoolBuilding(Renderer& r, Vec2 b, float s) {
    Color brick = Color::hex(0xD46E55), trim = Color::hex(0xF7EBD8), roof = Color::hex(0x6E58A8);
    float w = 520 * s, h = 220 * s;
    Rect body{b.x - w / 2, b.y - h, w, h};
    r.softShadow({b.x + 10, b.y}, w * 0.6f, 22 * s, 0.25f);
    // Roof
    r.quad({body.x - 26 * s, body.y + 4}, {body.x + body.w + 26 * s, body.y + 4}, {body.x + body.w - 30 * s, body.y - 52 * s},
           {body.x + 30 * s, body.y - 52 * s}, roof);
    for (int i = 0; i < 5; ++i) {
        float y = body.y - 50 * s + i * 11 * s;
        float t = i / 5.f;
        r.rect({body.x + 30 * s - t * 56 * s, y, body.w - 60 * s + t * 112 * s, 2 * s}, roof.darker(0.85f));
    }
    r.rect({body.x - 26 * s, body.y + 2, body.w + 52 * s, 6 * s}, roof.darker(0.75f));
    brickWall(r, body, brick, 16 * s);
    r.rectGradient({body.x, body.y, body.w, 22 * s}, shade(0.25f), shade(0));  // eave shadow
    // Center tower with clock
    Rect tower{b.x - 70 * s, body.y - 110 * s, 140 * s, 110 * s};
    brickWall(r, tower, brick.lighter(0.05f), 16 * s);
    r.triangle({tower.x - 18 * s, tower.y + 2}, {tower.x + tower.w + 18 * s, tower.y + 2}, {b.x, tower.y - 72 * s}, roof);
    r.triangle({b.x, tower.y + 2}, {tower.x + tower.w + 18 * s, tower.y + 2}, {b.x, tower.y - 72 * s}, roof.darker(0.85f));
    Vec2 cc{b.x, tower.y + 52 * s};
    r.circle(cc, 34 * s, trim.darker(0.85f));
    r.circle(cc, 30 * s, trim);
    for (int i = 0; i < 12; ++i) {
        float a = i * PI / 6;
        r.circle(cc + Vec2{std::cos(a), std::sin(a)} * 24 * s, 1.8f * s, Color::hex(0x6B5E7B));
    }
    r.line(cc, cc + Vec2{0, -20 * s}, 3 * s, Color::hex(0x3B2F4A));
    r.line(cc, cc + Vec2{14 * s, 0}, 3 * s, Color::hex(0x3B2F4A));
    r.circle(cc, 3 * s, Color::hex(0x3B2F4A));
    // Windows with sills and glare
    for (int i = 0; i < 6; ++i) {
        if (i == 2 || i == 3) continue;
        float x = body.x + 30 * s + i * 80 * s;
        for (int j = 0; j < 2; ++j) {
            Rect wr{x, body.y + 32 * s + j * 90 * s, 50 * s, 55 * s};
            r.rect({wr.x - 5 * s, wr.y - 5 * s, wr.w + 10 * s, wr.h + 10 * s}, trim);
            r.rectGradient(wr, Color::hex(0x9AD6F5), Color::hex(0x5FAEDC));
            r.quad({wr.x + 8 * s, wr.y}, {wr.x + 20 * s, wr.y}, {wr.x + 6 * s, wr.y + wr.h}, {wr.x - 6 * s + 6 * s, wr.y + wr.h},
                   Color(1, 1, 1, 0.22f));
            r.rect({wr.x + wr.w / 2 - 1.5f * s, wr.y, 3 * s, wr.h}, trim);
            r.rect({wr.x, wr.y + wr.h * 0.45f, wr.w, 3 * s}, trim);
            r.rect({wr.x - 8 * s, wr.y + wr.h + 4 * s, wr.w + 16 * s, 5 * s}, trim.darker(0.9f));
        }
    }
    // Steps and door
    r.rect({b.x - 70 * s, b.y - 10 * s, 140 * s, 10 * s}, Color::hex(0xC9C0B6));
    r.rect({b.x - 56 * s, b.y - 18 * s, 112 * s, 8 * s}, Color::hex(0xDDD5CC));
    Rect door{b.x - 40 * s, b.y - 112 * s, 80 * s, 94 * s};
    r.roundRect({door.x - 8 * s, door.y - 10 * s, door.w + 16 * s, door.h + 10 * s}, 30 * s, trim);
    r.roundRectGradient({door.x, door.y, door.w, door.h}, 26 * s, Color::hex(0x6E96D6), Color::hex(0x4C73B5));
    r.rect({b.x - 1.5f * s, door.y + 6 * s, 3 * s, door.h - 6 * s}, Color::hex(0x3F5F96));
    r.circle({b.x - 9 * s, door.y + 56 * s}, 4 * s, Color::hex(0xFFC93C));
    r.circle({b.x + 9 * s, door.y + 56 * s}, 4 * s, Color::hex(0xFFC93C));
    // Bushes at the base
    for (int side = -1; side <= 1; side += 2) {
        for (int k = 0; k < 3; ++k) {
            Vec2 p{b.x + side * (110 + k * 26) * s, b.y - 4 * s};
            r.circle(p, 16 * s, Color::hex(0x4F9F58));
            r.circle({p.x - 4 * s, p.y - 6 * s}, 9 * s, Color::hex(0x74C068));
        }
    }
}

void locker(Renderer& r, const Rect& rc, Color c, float open) {
    r.roundRectGradient(rc, 3, c.lighter(0.08f), c.darker(0.88f));
    r.rect({rc.x + 1, rc.y + 1, rc.w - 2, 3}, c.lighter(0.3f));
    r.rect({rc.x + rc.w - 3, rc.y, 3, rc.h}, c.darker(0.68f));
    r.rect({rc.x, rc.y, 2, rc.h}, c.darker(0.8f));
    for (int i = 0; i < 4; ++i) r.roundRect({rc.x + 7, rc.y + 7 + i * 5.f, rc.w - 14, 2.5f}, 1, c.darker(0.62f));
    r.roundRect({rc.x + rc.w - 11, rc.y + rc.h * 0.48f, 5, 12}, 2, Color::hex(0xD8D8E0));
    r.rect({rc.x + rc.w - 10, rc.y + rc.h * 0.48f + 8, 3, 3}, Color::hex(0x8A8A99));
    r.rect({rc.x + 6, rc.y + rc.h - 10, 14, 6}, Color(1, 1, 1, 0.5f));  // number plate
    if (open > 0) {
        r.rect({rc.x + 2, rc.y + 2, rc.w - 4, rc.h - 4}, Color::hex(0x2E2838));
        r.rect({rc.x + 4, rc.y + rc.h * 0.55f, rc.w - 8, 3}, Color::hex(0x5A506B));
        r.roundRect({rc.x + 8, rc.y + rc.h * 0.25f, 10, 14}, 2, Color::hex(0xFF7A59));
        r.roundRect({rc.x + 20, rc.y + rc.h * 0.3f, 8, 10}, 2, Color::hex(0x6CC4F2));
    }
}

void desk(Renderer& r, Vec2 c, float s, int variant) {
    Color top = Color::hex(0xE8BB80), edge = Color::hex(0xC9925C), leg = Color::hex(0x7A7486);
    r.softShadow({c.x, c.y + 23 * s}, 42 * s, 7 * s, 0.22f);
    r.beginOutline({c.x - 50 * s, c.y - 26 * s, 100 * s, 56 * s});
    // Legs (metal, with a highlight)
    for (int side = -1; side <= 1; side += 2) {
        float x = c.x + side * 31 * s - 2 * s;
        r.rect({x, c.y + 2 * s, 4.5f * s, 21 * s}, leg);
        r.rect({x + 0.8f * s, c.y + 2 * s, 1.2f * s, 21 * s}, leg.lighter(0.35f));
        r.ellipse({x + 2.2f * s, c.y + 23 * s}, 4 * s, 1.6f * s, leg.darker(0.7f));
    }
    r.rect({c.x - 33 * s, c.y + 14 * s, 66 * s, 3 * s}, leg.darker(0.9f));  // foot bar
    // Top surface with grain, and a front edge
    Rect t{c.x - 40 * s, c.y - 12 * s, 80 * s, 17 * s};
    r.roundRect({t.x, t.y + 4 * s, t.w, t.h}, 4 * s, edge);
    r.roundRect(t, 4 * s, top);
    r.pattern(Pattern::Grain, t, {160 * s, 40 * s}, Color(0.5f, 0.25f, 0.05f, 0.25f), {c.x * 1.7f, c.y});
    r.rect({t.x + 3 * s, t.y + 1.5f * s, t.w - 6 * s, 1.5f * s}, Color(1, 1, 1, 0.35f));
    // Something on the desk
    switch (variant % 4) {
        case 0:  // closed book
            r.roundRect({c.x - 26 * s, c.y - 10 * s, 20 * s, 12 * s}, 2 * s, Color::hex(0x5B8DEF));
            r.rect({c.x - 26 * s, c.y - 1 * s, 20 * s, 3 * s}, Color::hex(0xFFFDF7));
            break;
        case 1:  // pencil
            r.line({c.x + 8 * s, c.y - 4 * s}, {c.x + 28 * s, c.y - 8 * s}, 2.6f * s, Color::hex(0xFFC93C));
            r.line({c.x + 28 * s, c.y - 8 * s}, {c.x + 31 * s, c.y - 8.6f * s}, 2.2f * s, Color::hex(0x3B2F4A));
            r.line({c.x + 6 * s, c.y - 3.6f * s}, {c.x + 8 * s, c.y - 4 * s}, 2.6f * s, Color::hex(0xF486B8));
            break;
        case 2:  // paper
            r.rect({c.x - 12 * s, c.y - 10 * s, 22 * s, 13 * s}, Color::hex(0xFFFFFF));
            for (int l = 0; l < 3; ++l) r.rect({c.x - 9 * s, c.y - 7 * s + l * 3.5f * s, 16 * s, 1 * s}, Color::hex(0x9FC3E8));
            break;
        default:  // apple
            r.circle({c.x + 22 * s, c.y - 5 * s}, 5 * s, Color::hex(0xE5484D));
            r.circle({c.x + 20.5f * s, c.y - 6.5f * s}, 1.6f * s, Color(1, 1, 1, 0.6f));
            r.line({c.x + 22 * s, c.y - 10 * s}, {c.x + 23 * s, c.y - 13 * s}, 1.4f * s, Color::hex(0x6B4A2E));
            break;
    }
    r.endOutline(kOutline, 1.8f);
}


void chairBack(Renderer& r, Vec2 f, float s, Color c) {
    Color leg = Color::hex(0x7A7486);
    r.softShadow({f.x, f.y}, 24 * s, 5 * s, 0.22f);
    r.beginOutline({f.x - 40 * s, f.y - 60 * s, 80 * s, 66 * s});
    // Back legs and the seat's front edge peeking out underneath
    for (int side = -1; side <= 1; side += 2) {
        float x = f.x + side * 15 * s;
        r.rect({x - 2 * s, f.y - 20 * s, 4 * s, 20 * s}, leg);
        r.rect({x - 1.2f * s, f.y - 20 * s, 1.2f * s, 20 * s}, leg.lighter(0.35f));
    }
    r.roundRect({f.x - 20 * s, f.y - 24 * s, 40 * s, 7 * s}, 3 * s, c.darker(0.8f));
    // Two posts holding up the backrest
    for (int side = -1; side <= 1; side += 2) r.rect({f.x + side * 12 * s - 2 * s, f.y - 31 * s, 4 * s, 9 * s}, leg);
    // Curved plastic backrest with a hand hole and a shine
    Rect b{f.x - 19 * s, f.y - 45 * s, 38 * s, 16 * s};
    r.roundRectGradient(b, 7 * s, c.lighter(0.08f), c.darker(0.86f));
    r.roundRect({b.x + 12 * s, b.y + 4 * s, 14 * s, 4 * s}, 2 * s, c.darker(0.6f));
    r.roundRect({b.x + 4 * s, b.y + 2 * s, 9 * s, 3 * s}, 1.5f * s, Color(1, 1, 1, 0.35f));
    r.endOutline(kOutline, 1.8f);
}

void table(Renderer& r, const Rect& rc) {
    r.softShadow({rc.x + rc.w / 2, rc.y + rc.h + 14}, rc.w * 0.55f, 14, 0.25f);
    r.beginOutline({rc.x - 10, rc.y - 10, rc.w + 20, rc.h + 40});
    Color legC = Color::hex(0x7A7486);
    for (int side = -1; side <= 1; side += 2) {
        float x = rc.x + rc.w / 2 + side * rc.w * 0.36f;
        r.rect({x - 3, rc.y + rc.h, 6, 20}, legC);
        r.rect({x - 2, rc.y + rc.h, 1.5f, 20}, legC.lighter(0.3f));
    }
    r.roundRect({rc.x, rc.y + 9, rc.w, rc.h}, 10, Color::hex(0xB07A4C));
    r.roundRectGradient(rc, 10, Color::hex(0xF0C890), Color::hex(0xDEAE74));
    r.pattern(Pattern::Grain, rc, {260, 50}, Color(0.45f, 0.22f, 0.05f, 0.22f), {rc.x * 1.3f, 0});
    r.rect({rc.x + 10, rc.y + 3, rc.w - 20, 2}, Color(1, 1, 1, 0.45f));
    // Lunch trays with a little food on them
    int trays = std::max(1, (int)(rc.w / 120));
    for (int i = 0; i < trays; ++i) {
        float cx = rc.x + rc.w * (i + 0.5f) / trays;
        Rect t{cx - 34, rc.y + 12, 68, 40};
        r.roundRect({t.x + 2, t.y + 3, t.w, t.h}, 6, shade(0.15f));
        r.roundRect(t, 6, i % 2 ? Color::hex(0x9FD3F0) : Color::hex(0xF7B7C8));
        r.roundRect({t.x + 4, t.y + 4, 28, 32}, 4, Color(1, 1, 1, 0.35f));
        r.circle({t.x + 18, t.y + 20}, 9, Color::hex(0xFFFFFF));
        r.circle({t.x + 18, t.y + 20}, 6, i % 2 ? Color::hex(0xE5484D) : Color::hex(0xF2C14E));
        r.ellipse({t.x + 50, t.y + 14}, 10, 6, Color::hex(0x7CC46C));
        r.roundRect({t.x + 42, t.y + 24, 16, 12}, 3, Color::hex(0xFFFDF7));
        r.rect({t.x + 42, t.y + 24, 16, 4}, Color::hex(0x6CC4F2));
    }
    r.endOutline(kOutline, 1.8f);
}

void flower(Renderer& r, Vec2 c, Color petal, float s) {
    r.line({c.x, c.y}, {c.x, c.y + 12 * s}, 2 * s, Color::hex(0x4E9F55));
    r.ellipse({c.x + 4 * s, c.y + 8 * s}, 4 * s, 2 * s, Color::hex(0x5FAE62));
    for (int i = 0; i < 5; ++i) {
        float a = i * 2 * PI / 5;
        r.circle({c.x + std::cos(a) * 5 * s, c.y + std::sin(a) * 5 * s}, 4 * s, petal);
    }
    r.circle(c, 3 * s, Color::hex(0xFFD93D));
    r.circle({c.x - 1 * s, c.y - 1 * s}, 1.2f * s, Color(1, 1, 1, 0.7f));
}

void slide(Renderer& r, Vec2 p) {
    r.softShadow({p.x + 10, p.y}, 80, 14, 0.28f);
    r.beginOutline({p.x - 70, p.y - 135, 160, 145});
    Color metal = Color::hex(0xA9B4C6), metalDk = Color::hex(0x7D8899);
    // Ladder
    r.rect({p.x - 50, p.y - 110, 7, 110}, metalDk);
    r.rect({p.x - 22, p.y - 110, 7, 110}, metal);
    for (int i = 0; i < 5; ++i) r.roundRect({p.x - 50, p.y - 98 + i * 20.f, 35, 5}, 2, metal);
    // Platform with a roof rail
    r.roundRect({p.x - 56, p.y - 120, 68, 12}, 3, Color::hex(0xFFC93C));
    r.rect({p.x - 56, p.y - 112, 68, 4}, Color::hex(0xE0A020));
    // Slide chute with a shine
    r.quad({p.x - 16, p.y - 112}, {p.x + 10, p.y - 112}, {p.x + 76, p.y - 4}, {p.x + 48, p.y - 4}, Color::hex(0xFF6F59));
    r.quad({p.x - 10, p.y - 112}, {p.x - 2, p.y - 112}, {p.x + 60, p.y - 4}, {p.x + 54, p.y - 4}, Color(1, 1, 1, 0.3f));
    r.quad({p.x + 6, p.y - 112}, {p.x + 12, p.y - 112}, {p.x + 78, p.y - 4}, {p.x + 72, p.y - 4}, Color::hex(0xD94F3D));
    r.endOutline(kOutline, 2.f);
}

void shed(Renderer& r, Vec2 p) {
    r.softShadow({p.x + 10, p.y}, 90, 16, 0.3f);
    r.beginOutline({p.x - 95, p.y - 160, 190, 168});
    Color wood = Color::hex(0xC08A5C), roof = Color::hex(0x8E4F3C);
    Rect body{p.x - 70, p.y - 100, 140, 100};
    r.rect(body, wood);
    for (int i = 0; i < 7; ++i) r.rect({body.x + i * 20.f, body.y, 2, body.h}, wood.darker(0.8f));  // boards
    r.pattern(Pattern::Grain, body, {40, 200}, Color(0.4f, 0.2f, 0.05f, 0.2f));
    r.rectGradient({body.x, body.y, body.w, 20}, shade(0.25f), shade(0));
    r.triangle({p.x - 84, p.y - 98}, {p.x + 84, p.y - 98}, {p.x, p.y - 152}, roof);
    r.triangle({p.x, p.y - 98}, {p.x + 84, p.y - 98}, {p.x, p.y - 152}, roof.darker(0.85f));
    r.rect({p.x - 84, p.y - 102, 168, 6}, roof.darker(0.7f));
    // Door with a cross brace
    Rect d{p.x - 24, p.y - 66, 48, 66};
    r.rect(d, Color::hex(0x7A4C33));
    r.line({d.x + 4, d.y + 4}, {d.x + d.w - 4, d.y + d.h - 4}, 4, Color::hex(0x5E3A27));
    r.circle({p.x + 14, p.y - 32}, 3, Color::hex(0xFFC93C));
    // Little window
    r.rect({p.x - 4, p.y - 136, 8, 8}, Color::hex(0xFFF1C4));
    r.endOutline(kOutline, 2.f);
}

void tunnel(Renderer& r, Vec2 p) {
    r.softShadow({p.x, p.y}, 78, 13, 0.3f);
    r.beginOutline({p.x - 85, p.y - 70, 170, 76});
    Color c = Color::hex(0x5BA8FF);
    r.ellipse({p.x, p.y - 30}, 70, 34, c);
    for (int i = 0; i < 4; ++i) r.rect({p.x - 36 + i * 24.f, p.y - 62, 8, 64}, c.lighter(0.25f));
    r.ellipse({p.x, p.y - 44}, 50, 12, Color(1, 1, 1, 0.22f));
    r.ellipse({p.x - 50, p.y - 30}, 20, 30, c.darker(0.8f));
    r.ellipse({p.x - 48, p.y - 30}, 15, 25, Color::hex(0x23365E));
    r.ellipse({p.x + 50, p.y - 30}, 20, 30, c.darker(0.8f));
    r.ellipse({p.x + 52, p.y - 30}, 15, 25, Color::hex(0x23365E));
    r.endOutline(kOutline, 2.f);
}

void picnicTable(Renderer& r, Vec2 p) {
    r.softShadow({p.x, p.y}, 95, 14, 0.28f);
    r.beginOutline({p.x - 100, p.y - 60, 200, 66});
    Color wood = Color::hex(0xB98455), dk = Color::hex(0x7E5636);
    r.rect({p.x - 70, p.y - 34, 8, 34}, dk);
    r.rect({p.x + 62, p.y - 34, 8, 34}, dk);
    r.roundRect({p.x - 90, p.y - 20, 180, 10}, 3, wood.darker(0.9f));  // bench
    r.roundRect({p.x - 80, p.y - 52, 160, 18}, 3, wood);
    for (int i = 1; i < 4; ++i) r.rect({p.x - 80 + i * 40.f, p.y - 52, 2, 18}, dk);
    r.pattern(Pattern::Grain, {p.x - 80, p.y - 52, 160, 18}, {120, 30}, Color(0.4f, 0.2f, 0.05f, 0.25f));
    r.rect({p.x - 80, p.y - 36, 160, 4}, dk);
    r.rect({p.x - 78, p.y - 51, 156, 2}, Color(1, 1, 1, 0.25f));
    r.endOutline(kOutline, 2.f);
}

void rock(Renderer& r, Vec2 p) {
    r.softShadow({p.x + 4, p.y - 4}, 64, 14, 0.3f);
    r.beginOutline({p.x - 70, p.y - 80, 140, 84});
    r.ellipse({p.x, p.y - 30}, 60, 38, Color::hex(0x8F8C9C));
    r.ellipse({p.x - 6, p.y - 36}, 52, 30, Color::hex(0xA7A4B3));
    r.ellipse({p.x - 18, p.y - 48}, 24, 12, Color::hex(0xC4C2CE));
    r.pattern(Pattern::Speckle, {p.x - 60, p.y - 68, 120, 76}, {80, 80}, Color(0.3f, 0.3f, 0.35f, 0.5f));
    r.ellipse({p.x + 26, p.y - 18}, 14, 8, Color::hex(0x6FAE5E, 0.8f));  // moss
    r.endOutline(kOutline, 2.f);
}

void sandbox(Renderer& r, const Rect& rc) {
    r.softShadow({rc.x + rc.w / 2, rc.y + rc.h}, rc.w * 0.55f, 12, 0.25f);
    Color wood = Color::hex(0xB98455);
    r.roundRect({rc.x, rc.y + 6, rc.w, rc.h}, 10, wood.darker(0.75f));
    r.roundRect(rc, 10, wood);
    r.pattern(Pattern::Grain, rc, {180, 30}, Color(0.4f, 0.2f, 0.05f, 0.25f));
    Rect in{rc.x + 12, rc.y + 12, rc.w - 24, rc.h - 24};
    r.roundRectGradient(in, 8, Color::hex(0xEBD08F), Color::hex(0xF6E2AE));
    r.pattern(Pattern::Speckle, in, {90, 90}, Color(0.6f, 0.45f, 0.2f, 0.8f));
    r.rect({in.x, in.y, in.w, 6}, shade(0.12f));
    // Bucket and spade
    Vec2 b{in.x + in.w * 0.72f, in.y + in.h * 0.6f};
    r.quad({b.x - 12, b.y - 16}, {b.x + 12, b.y - 16}, {b.x + 9, b.y + 4}, {b.x - 9, b.y + 4}, Color::hex(0x5BA8FF));
    r.ellipse({b.x, b.y - 16}, 12, 4, Color::hex(0x3F86DB));
    r.arc({b.x, b.y - 16}, 11, 1.5f, PI, 2 * PI, Color::hex(0x3B2F4A));
    r.line({in.x + 40, in.y + 30}, {in.x + 70, in.y + 18}, 3, Color::hex(0xFFC93C));
    r.ellipse({in.x + 36, in.y + 32}, 8, 6, Color::hex(0xFF6F59));
    // A little sand castle
    Vec2 c{in.x + in.w * 0.35f, in.y + in.h * 0.75f};
    r.rect({c.x - 14, c.y - 16, 28, 16}, Color::hex(0xE0BE78));
    for (int i = 0; i < 3; ++i) r.rect({c.x - 14 + i * 11.f, c.y - 21, 6, 6}, Color::hex(0xE0BE78));
    r.triangle({c.x, c.y - 34}, {c.x, c.y - 26}, {c.x + 9, c.y - 30}, Color::hex(0xFF6F59));
    r.line({c.x, c.y - 34}, {c.x, c.y - 16}, 1.2f, Color::hex(0x6B5E7B));
}

void cone(Renderer& r, Vec2 c) {
    r.softShadow({c.x, c.y}, 16, 5, 0.3f);
    r.beginOutline({c.x - 20, c.y - 34, 40, 38});
    r.roundRect({c.x - 15, c.y - 5, 30, 6}, 2, Color::hex(0xE85A3C));
    r.triangle({c.x - 11, c.y - 3}, {c.x + 11, c.y - 3}, {c.x, c.y - 30}, Color::hex(0xFF7A59));
    r.quad({c.x - 7.5f, c.y - 13}, {c.x + 7.5f, c.y - 13}, {c.x + 5.5f, c.y - 18}, {c.x - 5.5f, c.y - 18}, Color(1, 1, 1, 0.9f));
    r.triangle({c.x, c.y - 30}, {c.x + 11, c.y - 3}, {c.x + 4, c.y - 3}, Color(0.4f, 0.1f, 0.05f, 0.18f));
    r.endOutline(kOutline, 1.6f);
}

void ball(Renderer& r, Vec2 c, float rad, Color col) {
    r.circle(c, rad + 1.6f, kOutline);
    r.circle(c, rad, col);
    r.circle({c.x + rad * 0.2f, c.y + rad * 0.2f}, rad * 0.75f, col.darker(0.88f).withAlpha(0.5f));
    r.circle({c.x - rad * 0.35f, c.y - rad * 0.35f}, rad * 0.3f, Color(1, 1, 1, 0.55f));
}

void playground(Renderer& r, float time) {
    const float W = Renderer::W;
    grass(r, {0, 96, W, Renderer::H - 96}, time);
    // School wall along the top
    brickWall(r, {0, 0, W, 92}, Color::hex(0xD46E55), 16);
    for (int i = 0; i < 6; ++i) {
        Rect w{64 + i * 210.f, 14, 76, 48};
        r.rect({w.x - 6, w.y - 6, w.w + 12, w.h + 12}, Color::hex(0xF7EBD8));
        r.rectGradient(w, Color::hex(0x9AD6F5), Color::hex(0x5FAEDC));
        r.quad({w.x + 10, w.y}, {w.x + 24, w.y}, {w.x + 10, w.y + w.h}, {w.x - 4 + 4, w.y + w.h}, Color(1, 1, 1, 0.22f));
        r.rect({w.x + w.w / 2 - 2, w.y, 4, w.h}, Color::hex(0xF7EBD8));
        r.rect({w.x - 10, w.y + w.h + 5, w.w + 20, 6}, Color::hex(0xE6D6BE));
    }
    // Concrete footing and its shadow on the grass
    r.rectGradient({0, 88, W, 14}, Color::hex(0xCFC6BA), Color::hex(0xB3A99C));
    r.pattern(Pattern::Speckle, {0, 88, W, 14}, {120, 120}, Color(0.3f, 0.3f, 0.3f, 0.5f));
    r.rectGradient({0, 102, W, 30}, shade(0.22f), shade(0));
    // Flower bed
    for (int i = 0; i < 14; ++i) {
        float x = 30 + i * 92.f + hash01(i, 61) * 30;
        static const Color petals[] = {Color::hex(0xFF8FB1), Color::hex(0xFFD93D), Color::hex(0xFFFFFF), Color::hex(0xB28DFF)};
        flower(r, {x, 116 + hash01(i, 62) * 6}, petals[i % 4], 0.9f);
    }
}

void cafeteria(Renderer& r, float time) {
    const float W = Renderer::W, floorY = 200;
    Color wall = Color::hex(0xBFE5DA);
    r.rectGradient({0, 0, W, floorY}, wall.lighter(0.3f), wall);
    r.pattern(Pattern::Noise, {0, 0, W, floorY}, {300, 300}, Color(0.2f, 0.4f, 0.35f, 0.08f));
    // Subway-tile wainscot
    Rect wt{0, 150, W, 50};
    r.rect(wt, Color::hex(0xF4FBF8));
    for (int row = 0; row < 4; ++row)
        for (float x = (row % 2) * -15.f; x < W; x += 30) {
            r.rect({x + 1, wt.y + row * 12.5f + 1, 28, 10.5f}, Color::hex(0xE3F2EC));
        }
    r.rect({0, 146, W, 5}, Color::hex(0x5FB3A1));
    r.rect({0, 194, W, 8}, Color::hex(0x4E9A8A));
    // Windows
    for (int i = 0; i < 4; ++i) window(r, {130 + i * 290.f, 34, 140, 80}, time + i * 3, Color(), false);
    // Bunting
    for (int i = 0; i < 26; ++i) {
        float x0 = i * 50.f, x1 = x0 + 50;
        float sag = [](float x) { return 8 + std::sin(x / 1280.f * PI * 4) * 6; }(x0 + 25);
        static const Color flags[] = {Color::hex(0xFF7A59), Color::hex(0xFFC93C), Color::hex(0x2FB5A0), Color::hex(0x8E6BDB), Color::hex(0xF486B8)};
        r.line({x0, 10 + sag}, {x1, 10 + sag}, 1.5f, Color::hex(0x6B5E7B));
        r.triangle({x0 + 8, 10 + sag}, {x1 - 8, 10 + sag}, {x0 + 25, 32 + sag}, flags[i % 5]);
    }
    // Floor
    tileFloor(r, {0, floorY, W, Renderer::H - floorY}, Color::hex(0xF3EADB), Color::hex(0xE4D6BF), 64, {0, floorY});
    r.rectGradient({0, floorY, W, 40}, shade(0.18f), shade(0));
}

void classroom(Renderer& r, float time, Color wall) {
    const float W = Renderer::W, floorY = 262;
    // Walls: soft gradient, gentle wallpaper stripes, and a little texture
    r.rectGradient({0, 0, W, floorY}, wall.lighter(0.25f), wall);
    for (float x = 0; x < W; x += 44) r.rect({x, 0, 20, floorY}, Color(1, 1, 1, 0.12f));
    r.pattern(Pattern::Noise, {0, 0, W, floorY}, {300, 300}, Color(0.4f, 0.25f, 0.2f, 0.06f));
    // Wainscot panels and chair rail
    Color wood = Color::hex(0xC99467);
    r.rectGradient({0, 196, W, 56}, wood.lighter(0.08f), wood.darker(0.92f));
    r.pattern(Pattern::Grain, {0, 196, W, 56}, {400, 60}, Color(0.4f, 0.2f, 0.05f, 0.2f));
    for (float x = 14; x < W; x += 116) {
        r.roundRectOutline({x, 204, 100, 40}, 3, 2, wood.darker(0.82f));
        r.rect({x + 2, 206, 96, 1.5f}, wood.lighter(0.25f));
    }
    r.rect({0, 188, W, 9}, wood.darker(0.85f));
    r.rect({0, 188, W, 3}, wood.lighter(0.2f));
    r.rect({0, 250, W, 12}, Color::hex(0x8C5A3C));
    r.rect({0, 250, W, 2}, Color::hex(0xA9734F));

    // Floor, darker toward the back wall
    woodFloor(r, {0, floorY, W, Renderer::H - floorY}, Color::hex(0xDDB07A), 36);
    r.rectGradient({0, floorY, W, 60}, shade(0.22f), shade(0));
    rug(r, {150, 345, 980, 190}, Color::hex(0xA9C9A4), Color::hex(0xD98E6A));

    // Window with curtains and light shafts
    Rect win{1060, 80, 172, 140};
    window(r, win, time, Color::hex(0xF2A7B9));
    corkBoard(r, {18, 108, 208, 72});
    pottedPlant(r, {1240, 318}, 0.85f, time);
}
}  // namespace Scenery
