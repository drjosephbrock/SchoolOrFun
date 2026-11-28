#include "game/CharacterArt.h"
#include <cmath>

namespace {
const Color kInk = Color::hex(0x2B2233);
const Color kWhite = Color::hex(0xFFFFFF);

bool is(const Appearance& a, Category c, const char* id) {
    return Catalog::options(c)[std::clamp(a[c], 0, (int)Catalog::options(c).size() - 1)].id == id;
}

Color rainbow(int i, float t) {
    static const Color cs[] = {Color::hex(0xFF6B6B), Color::hex(0xFFB347), Color::hex(0xFFE66D),
                               Color::hex(0x7ED957), Color::hex(0x5BC0EB), Color::hex(0xB28DFF)};
    return cs[((i + (int)(t * 4)) % 6 + 6) % 6];
}

struct Ctx {
    Renderer& r;
    const Appearance& a;
    const Pose& p;
    int dir;  // -1 left, +1 right, 0 front/back
    bool back;
    Color skin, hair, top, bottom, shoe;
};

void drawLegsAndShoes(Ctx& c, float bob) {
    if (c.p.seated) return;
    Renderer& r = c.r;
    float s = std::sin(c.p.walkPhase);
    float liftL = c.p.walking ? std::max(0.f, s) * 5 : 0, liftR = c.p.walking ? std::max(0.f, -s) * 5 : 0;
    float spread = c.dir != 0 ? 3.f : 6.f;
    float strideL = c.dir != 0 && c.p.walking ? s * 5 * c.dir : 0;

    bool skirt = is(c.a, Category::Bottom, "bottom.skirt") || is(c.a, Category::Bottom, "bottom.rainbowskirt") ||
                 is(c.a, Category::Top, "top.dress");
    bool shorts = is(c.a, Category::Bottom, "bottom.shorts");
    bool leggings = is(c.a, Category::Bottom, "bottom.leggings");
    bool boots = is(c.a, Category::Shoes, "shoes.boots");

    for (int side = -1; side <= 1; side += 2) {
        float lift = side < 0 ? liftL : liftR;
        float x = side * spread + (side < 0 ? strideL : -strideL);
        float top = -28 + bob, bottomY = -4 - lift;
        Rect leg{x - 4.5f, top, 9, bottomY - top};
        Color legColor = (skirt || shorts) ? c.skin : (leggings ? c.bottom.darker(0.8f) : c.bottom);
        r.roundRect(leg, 3, legColor);
        if (shorts) r.roundRect({x - 5.5f, top, 11, 12}, 3, c.bottom);
        // Shoes
        Vec2 f{x + c.dir * 2.f, -3 - lift};
        if (boots) {
            r.roundRect({x - 5.5f, -14 - lift, 11, 11}, 3, c.shoe);
            r.ellipse({f.x, f.y}, 7, 4, c.shoe.darker(0.85f));
        } else if (is(c.a, Category::Shoes, "shoes.sandals")) {
            r.ellipse(f, 6, 3.5f, c.skin.darker(0.95f));
            r.rect({f.x - 6, f.y - 2, 12, 2}, c.shoe);
            r.ellipse({f.x, f.y + 2}, 6.5f, 1.8f, c.shoe.darker(0.7f));
        } else if (is(c.a, Category::Shoes, "shoes.flats")) {
            r.ellipse(f, 6.5f, 3.5f, c.shoe);
        } else {  // sneakers / light-up
            r.ellipse({f.x, f.y + 1}, 7.5f, 3.5f, kWhite);
            r.ellipse({f.x, f.y - 1}, 6.5f, 4, c.shoe);
            if (is(c.a, Category::Shoes, "shoes.lightup")) {
                float blink = std::sin(c.p.time * 10 + side) > 0 ? 1.f : 0.4f;
                r.ellipse({f.x, f.y + 2}, 7, 1.6f, rainbow(side + 2, c.p.time).withAlpha(blink));
            }
        }
    }
}

void drawArms(Ctx& c, float bob, bool front) {
    Renderer& r = c.r;
    float swing = c.p.walking ? std::sin(c.p.walkPhase) * 6 : 0;
    bool shortSleeve = is(c.a, Category::Top, "top.tshirt") || is(c.a, Category::Top, "top.dress");
    bool sleeveless = is(c.a, Category::Top, "top.sequin");
    for (int side = -1; side <= 1; side += 2) {
        if (c.dir != 0 && side != c.dir && front) continue;  // far arm is hidden in profile
        if (c.dir != 0 && side == c.dir && !front) continue;
        float sx = c.dir != 0 ? 0.f : side * 15.f;
        float sw = side * swing;
        Vec2 shoulder{sx, -48 + bob};
        Vec2 hand{sx + (c.dir != 0 ? sw * c.dir : side * 2.f), -28 + bob + (c.dir != 0 ? 0 : sw * 0.3f)};
        if (c.p.seated && c.back) hand = {side * 21.f, -50 + bob};  // elbows out, hands on the desk
        Color sleeve = sleeveless ? c.skin : c.top;
        r.line(shoulder, hand, 7, c.skin);
        if (!sleeveless) {
            Vec2 mid = shortSleeve ? lerpv(shoulder, hand, 0.4f) : lerpv(shoulder, hand, 0.85f);
            r.line(shoulder, mid, 8, sleeve);
        }
        r.circle(shoulder, 4, sleeve);
        r.circle(hand, 4, c.skin);
    }
}

void drawTorso(Ctx& c, float bob) {
    Renderer& r = c.r;
    const Appearance& a = c.a;
    float y0 = -52 + bob, h = 28;
    float w = c.dir != 0 ? 20.f : 28.f;
    Rect torso{-w / 2, y0, w, h};

    // Bottom clothing that sits on the hips.
    if (!c.p.seated) {
        if (is(a, Category::Top, "top.dress")) {
            r.quad({-w / 2, y0 + 18}, {w / 2, y0 + 18}, {w / 2 + 8, y0 + 36}, {-w / 2 - 8, y0 + 36}, c.top.darker(0.92f));
        } else if (is(a, Category::Bottom, "bottom.skirt")) {
            r.quad({-w / 2, y0 + 22}, {w / 2, y0 + 22}, {w / 2 + 6, y0 + 38}, {-w / 2 - 6, y0 + 38}, c.bottom);
        } else if (is(a, Category::Bottom, "bottom.rainbowskirt")) {
            for (int i = 0; i < 4; ++i) {
                float t0 = i / 4.f, t1 = (i + 1) / 4.f;
                float ya = y0 + 22 + t0 * 16, yb = y0 + 22 + t1 * 16;
                float xa = w / 2 + t0 * 6, xb = w / 2 + t1 * 6;
                r.quad({-xa, ya}, {xa, ya}, {xb, yb}, {-xb, yb}, rainbow(i, 0));
            }
        } else {
            r.roundRect({-w / 2, y0 + 20, w, 10}, 3, c.bottom);  // hips / waistband
        }
    }

    if (is(a, Category::Top, "top.hoodie") || is(a, Category::Top, "top.starhoodie")) {
        if (!c.back) r.ellipse({0, y0 + 1}, w * 0.42f, 5, c.top.darker(0.8f));  // hood behind neck
        r.roundRect(torso, 8, c.top);
        if (c.back) {
            r.ellipse({0, y0 + 6}, w * 0.38f, 9, c.top.darker(0.88f));  // hood on the back
        } else if (c.dir == 0) {
            r.roundRect({-w * 0.3f, y0 + 16, w * 0.6f, 9}, 3, c.top.darker(0.88f));  // pocket
            r.line({-4, y0 + 3}, {-4, y0 + 11}, 1.5f, kWhite);
            r.line({4, y0 + 3}, {4, y0 + 11}, 1.5f, kWhite);
            if (is(a, Category::Top, "top.starhoodie")) r.star({0, y0 + 11}, 7, 3, Color::hex(0xFFD93D));
        }
    } else if (is(a, Category::Top, "top.sweater")) {
        r.roundRect(torso, 7, c.top);
        for (int i = 0; i < 3; ++i) r.rect({-w / 2 + 1, y0 + 6 + i * 7, w - 2, 2.5f}, c.top.darker(0.82f));
    } else if (is(a, Category::Top, "top.buttonup")) {
        r.roundRect(torso, 6, c.top);
        if (!c.back && c.dir == 0) {
            r.triangle({-7, y0}, {0, y0 + 6}, {-1, y0}, kWhite);
            r.triangle({7, y0}, {0, y0 + 6}, {1, y0}, kWhite);
            for (int i = 0; i < 3; ++i) r.circle({0, y0 + 10 + i * 6}, 1.4f, c.top.darker(0.6f));
        }
    } else if (is(a, Category::Top, "top.sequin")) {
        r.roundRect(torso, 6, c.top);
        for (int i = 0; i < 9; ++i) {
            float px = -w / 2 + 4 + (i % 3) * (w - 8) / 2, py = y0 + 5 + (i / 3) * 8;
            float tw = 0.5f + 0.5f * std::sin(c.p.time * 6 + i * 1.7f);
            r.circle({px, py}, 1.6f, kWhite.withAlpha(0.3f + 0.7f * tw));
        }
    } else if (is(a, Category::Top, "top.dress")) {
        r.roundRect({-w / 2, y0, w, h - 4}, 6, c.top);
        r.rect({-w / 2, y0 + 16, w, 3}, c.top.darker(0.8f));
    } else {  // t-shirt
        r.roundRect(torso, 6, c.top);
        if (!c.back && c.dir == 0) r.arc({0, y0}, 5, 2, 0.1f * PI, 0.9f * PI, c.top.darker(0.75f));
    }

    // Shade the lower torso and add a soft light on the chest, so clothes look rounded.
    if (!is(a, Category::Top, "top.dress")) {
        r.roundRectGradient({-w / 2, y0 + h * 0.45f, w, h * 0.55f}, 6, Color(0.1f, 0.05f, 0.15f, 0), Color(0.1f, 0.05f, 0.15f, 0.18f));
    }
    r.radial({-w * 0.18f, y0 + 8}, w * 0.35f, 7, Color(1, 1, 1, 0.14f), Color(1, 1, 1, 0));

    if (is(a, Category::Accessory, "acc.backpack")) {
        Color bp = Color::hex(0xE86A5C);
        if (c.back) {
            r.roundRect({-12, y0 + 2, 24, 24}, 6, bp);
            r.roundRect({-8, y0 + 14, 16, 9}, 3, bp.darker(0.85f));
        } else if (c.dir != 0) {
            r.roundRect({-c.dir * 16.f - 6, y0 + 3, 12, 22}, 5, bp);
        } else {
            r.line({-9, y0}, {-10, y0 + 20}, 3, bp);
            r.line({9, y0}, {10, y0 + 20}, 3, bp);
        }
    }
}

void drawHairBack(Ctx& c, Vec2 hc) {
    Renderer& r = c.r;
    const Appearance& a = c.a;
    Color h = c.hair;
    float ox = -c.dir * 4.f;
    if (is(a, Category::HairStyle, "hair.long")) {
        r.roundRect({hc.x - 24 + ox, hc.y - 14, 48, 44}, 16, h);
    } else if (is(a, Category::HairStyle, "hair.bob")) {
        r.roundRect({hc.x - 25 + ox, hc.y - 16, 50, 34}, 16, h);
    } else if (is(a, Category::HairStyle, "hair.curly")) {
        for (int i = 0; i < 10; ++i) {
            float ang = PI * 0.9f + i * PI * 1.2f / 9;
            r.circle({hc.x + ox + std::cos(ang) * 22, hc.y + 2 + std::sin(ang) * 22}, 10, h);
        }
        r.circle({hc.x + ox, hc.y - 2}, 26, h);
    } else if (is(a, Category::HairStyle, "hair.braids")) {
        for (int side = -1; side <= 1; side += 2) {
            if (c.dir != 0 && side == c.dir) continue;
            float bx = hc.x + side * 20 + ox;
            for (int k = 0; k < 5; ++k) r.circle({bx, hc.y + 6 + k * 7}, 5.f - k * 0.3f, k % 2 ? h.darker(0.85f) : h);
            r.circle({bx, hc.y + 42}, 3, Color::hex(0xFF8FB1));
        }
    } else if (is(a, Category::HairStyle, "hair.ponytail")) {
        if (c.dir != 0 || c.back) {
            float tx = c.back ? hc.x : hc.x - c.dir * 22;
            r.ellipse({tx, hc.y - 4}, 7, 9, h.darker(0.9f));
            r.ellipse({tx + (c.back ? 0 : -c.dir * 4), hc.y + 12}, 6, 14, h);
        } else {
            r.ellipse({hc.x + 18, hc.y + 6}, 6, 13, h);  // peeking out to the side
        }
    }
}

void drawHairFront(Ctx& c, Vec2 hc) {
    Renderer& r = c.r;
    const Appearance& a = c.a;
    Color h = c.hair;
    float ox = -c.dir * 3.f;
    bool mohawk = is(a, Category::HairStyle, "hair.mohawk");

    if (c.back) {
        // From behind, hair covers most of the head.
        if (mohawk) {
            r.pie(hc, 22.5f, PI, 2 * PI, h.darker(0.6f).withAlpha(0.5f));
        } else {
            r.circle({hc.x, hc.y - 1}, 23.5f, h);
            if (is(a, Category::HairStyle, "hair.long") || is(a, Category::HairStyle, "hair.bob"))
                r.roundRect({hc.x - 24, hc.y, 48, is(a, Category::HairStyle, "hair.long") ? 30.f : 18.f}, 12, h);
        }
    } else if (mohawk) {
        r.pie({hc.x + ox, hc.y + 1}, 23, PI * 1.05f, PI * 1.95f, h.darker(0.6f).withAlpha(0.55f));
        for (int i = 0; i < 5; ++i) {
            float x = hc.x + ox * 0.5f - 10 + i * 5;
            r.triangle({x - 4, hc.y - 18}, {x + 4, hc.y - 18}, {x + 1, hc.y - 34 + std::abs(i - 2) * 3}, h);
        }
    } else {
        // Cap of hair over the top of the head plus a soft, swoopy fringe.
        r.pie({hc.x + ox, hc.y - 6}, 24, PI * 1.0f, PI * 2.0f, h);
        r.ellipse({hc.x + ox, hc.y - 7}, 24, 6, h);
        if (is(a, Category::HairStyle, "hair.curly")) {
            for (int i = 0; i < 6; ++i) r.circle({hc.x + ox - 17 + i * 7, hc.y - 12 + (i % 2) * 3}, 6.5f, h);
        } else if (c.dir == 0) {
            r.ellipse({hc.x - 9, hc.y - 8}, 13, 6, h);
            r.triangle({hc.x - 2, hc.y - 12}, {hc.x + 16, hc.y - 12}, {hc.x + 14, hc.y - 1}, h);
            r.ellipse({hc.x + 13, hc.y - 9}, 9, 5, h);
            bool longSides = is(a, Category::HairStyle, "hair.bob") || is(a, Category::HairStyle, "hair.long") ||
                             is(a, Category::HairStyle, "hair.braids");
            r.roundRect({hc.x - 25, hc.y - 10, 8, longSides ? 26.f : 12.f}, 4, h);
            r.roundRect({hc.x + 17, hc.y - 10, 8, longSides ? 26.f : 12.f}, 4, h);
        } else {
            r.ellipse({hc.x - c.dir * 4, hc.y - 9}, 18, 7, h);
            r.ellipse({hc.x - c.dir * 15, hc.y - 1}, 9, 13, h);
        }
    }
    if (is(a, Category::HairStyle, "hair.spacebuns")) {
        for (int side = -1; side <= 1; side += 2) {
            r.circle({hc.x + side * 16 + ox, hc.y - 22}, 10, h);
            r.circle({hc.x + side * 16 + ox - 3, hc.y - 25}, 3, h.lighter(0.3f));
        }
    }
}

int eyeShape(const Appearance& a) {
    const char* shapes[] = {"eyes.round", "eyes.almond", "eyes.happy", "eyes.wide", "eyes.sparkle"};
    for (int i = 0; i < 5; ++i)
        if (is(a, Category::EyeShape, shapes[i])) return i;
    return 0;
}

// Big, glossy chibi eyes: white, a two-tone iris, a pupil, two catch-lights,
// and a dark upper lid with a little lash flick at the outer corner.
// `side` is -1 for the left eye and +1 for the right (which way the lash points).
void drawEye(Ctx& c, Vec2 e, float blink, int side) {
    Renderer& r = c.r;
    Color iris = Catalog::color(Category::EyeColor, c.a[Category::EyeColor]);
    int shape = eyeShape(c.a);
    bool closed = shape == 2 || blink < 0.2f || c.p.mood == Mood::Happy;
    if (closed) {
        // Happy, closed eyes: a thick upturned arc (^ ^).
        r.arc({e.x, e.y + 3.5f}, 5.2f, 2.4f, PI * 1.12f, PI * 1.88f, kInk);
        return;
    }
    float prof = c.dir != 0 ? 0.78f : 1.f;  // narrower in profile
    float rx = (shape == 1 ? 6.6f : shape == 3 ? 6.4f : 5.8f) * prof;
    float ry = (shape == 1 ? 5.0f : shape == 3 ? 8.2f : 7.0f) * blink;
    if (c.p.mood == Mood::Surprised) ry *= 1.12f;
    float look = c.dir * 1.6f;
    r.ellipse(e, rx, ry, kWhite);
    // Iris: darker on top, lighter towards the bottom.
    Vec2 ic{e.x + look, e.y + 0.8f};
    float irx = rx * 0.8f, iry = ry * 0.84f;
    r.ellipse(ic, irx, iry, iris.darker(0.8f));
    r.ellipse({ic.x, ic.y + iry * 0.22f}, irx * 0.86f, iry * 0.72f, iris);
    r.ellipse({ic.x, ic.y + iry * 0.5f}, irx * 0.6f, iry * 0.34f, iris.lighter(0.3f));
    float pr = c.p.mood == Mood::Surprised ? 0.32f : 0.45f;
    r.ellipse({ic.x, ic.y + 0.3f}, irx * pr, iry * pr, kInk);
    // Catch-lights
    if (shape == 4) {
        r.star({e.x - 1.6f + look * 0.5f, e.y - 2.2f}, 3.2f, 1.2f, kWhite, c.p.time);
    } else {
        r.circle({e.x - 1.9f + look * 0.5f, e.y - 2.4f}, 2.0f, kWhite);
    }
    r.circle({e.x + 1.9f + look * 0.5f, e.y + 2.8f}, 0.95f, kWhite.withAlpha(0.9f));
    // Upper lid (a circle arc that hugs the top of the eye) and a lash flick.
    float R = rx + 0.8f;
    r.arc({e.x, e.y - ry + R - 0.4f}, R, 2.3f, PI * 1.08f, PI * 1.92f, kInk);
    float outer = side * (c.dir != 0 ? c.dir * side : 1);
    Vec2 corner{e.x + outer * (rx + 0.2f), e.y - ry * 0.35f};
    r.line(corner, {corner.x + outer * 2.8f, corner.y - 2.6f}, 1.8f, kInk);
    if (shape == 4) r.line({corner.x - outer * 2.f, corner.y - ry * 0.45f}, {corner.x + outer * 1.2f, corner.y - ry * 0.45f - 3.4f}, 1.4f, kInk);
}

// Eyebrows sit on top of the fringe (like in cartoons) so they always show.
void drawBrows(Ctx& c, Vec2 hc) {
    if (c.back) return;
    Renderer& r = c.r;
    Color bc = c.hair.darker(0.62f);
    float y = hc.y - 6;
    for (int side = -1; side <= 1; side += 2) {
        if (c.dir != 0 && side != c.dir) continue;
        float x = c.dir != 0 ? hc.x + c.dir * 10 : hc.x + side * 8.5f;
        // Inner/outer heights; negative is up.
        float in = 0, out = 0;
        switch (c.p.mood) {
            case Mood::Content: in = 0.5f, out = -0.8f; break;
            case Mood::Happy: in = -1.5f, out = -2.5f; break;
            case Mood::Worried: in = -3.5f, out = 1.2f; break;
            case Mood::Surprised: in = -4.f, out = -4.f; break;
        }
        float dirIn = c.dir != 0 ? -c.dir : -side;  // which way is "towards the nose"
        Vec2 a{x + dirIn * 4.f, y + in}, b{x - dirIn * 4.f, y + out};
        Vec2 mid = lerpv(a, b, 0.5f) + Vec2{0, -1.2f};
        r.line(a, mid, 2.4f, bc);
        r.line(mid, b, 2.4f, bc);
        r.circle(a, 1.2f, bc);
        r.circle(b, 1.2f, bc);
    }
}

void drawFace(Ctx& c, Vec2 hc) {
    Renderer& r = c.r;
    const Appearance& a = c.a;
    float blinkT = std::fmod(c.p.time + (float)(a.name.size() * 0.37f), 4.f);
    float blink = blinkT < 0.12f ? 0.1f : 1.f;
    Vec2 eL{hc.x - 8.5f, hc.y + 4}, eR{hc.x + 8.5f, hc.y + 4};
    if (c.dir != 0) eL = eR = {hc.x + c.dir * 10, hc.y + 4};

    // A faint natural rosiness on the cheeks, under any chosen blush.
    for (int side = -1; side <= 1; side += 2) {
        if (c.dir != 0 && side != c.dir) continue;
        float cx = c.dir != 0 ? hc.x + c.dir * 7 : hc.x + side * 13.5f;
        r.radial({cx, hc.y + 12}, 6, 3.6f, Color::hex(0xFF8A8A, 0.22f), Color::hex(0xFF8A8A, 0));
    }

    // Eyeshadow / sparkle under the eyes.
    if (is(a, Category::Sparkle, "sparkle.glitter")) {
        for (Vec2 e : {eL, eR}) {
            r.ellipse({e.x, e.y - 4}, 6.5f, 3.5f, Color::hex(0xC9A0FF, 0.7f));
            for (int i = 0; i < 3; ++i) {
                float tw = 0.5f + 0.5f * std::sin(c.p.time * 5 + i * 2 + e.x);
                r.circle({e.x - 4 + i * 4, e.y - 6}, 0.9f, kWhite.withAlpha(tw));
            }
        }
    }
    drawEye(c, eL, blink, -1);
    if (c.dir == 0) drawEye(c, eR, blink, 1);

    Color blush = Catalog::color(Category::Blush, a[Category::Blush]);
    if (blush.a > 0) {
        for (int side = -1; side <= 1; side += 2) {
            if (c.dir != 0 && side != c.dir) continue;
            Vec2 bp = c.dir != 0 ? Vec2{hc.x + c.dir * 6, hc.y + 13} : Vec2{hc.x + side * 14, hc.y + 13};
            r.radial(bp, 6, 3.6f, blush, blush.withAlpha(0));
            r.line({bp.x - 2.6f, bp.y - 0.4f}, {bp.x - 1.2f, bp.y - 1.6f}, 1, Color(1, 1, 1, 0.5f));
            r.line({bp.x + 0.2f, bp.y - 0.4f}, {bp.x + 1.6f, bp.y - 1.6f}, 1, Color(1, 1, 1, 0.5f));
        }
    }
    if (is(a, Category::Sparkle, "sparkle.gems")) {
        Color gem = Color::hex(0x7FE7FF);
        for (int side = -1; side <= 1; side += 2) {
            if (c.dir != 0 && side != c.dir) continue;
            float gx = c.dir != 0 ? hc.x + c.dir * 16 : hc.x + side * 15;
            for (int i = 0; i < 3; ++i) {
                Vec2 p{gx + side * (i == 1 ? 1.5f : 0), hc.y + 1 + i * 3};
                r.quad({p.x, p.y - 1.6f}, {p.x + 1.4f, p.y}, {p.x, p.y + 1.6f}, {p.x - 1.4f, p.y}, gem);
            }
        }
    }

    // Nose: a tiny soft shadow (front) or a button bump (profile).
    if (c.dir == 0) r.ellipse({hc.x + 0.5f, hc.y + 11.5f}, 1.7f, 1.2f, c.skin.darker(0.82f));
    else r.circle({hc.x + c.dir * 21.5f, hc.y + 8}, 2.4f, c.skin.darker(0.92f));

    // Mouth, shaped by mood and tinted by any lip colour.
    Vec2 m{hc.x + c.dir * 12, hc.y + 15.5f};
    Color lips = Catalog::color(Category::Lips, a[Category::Lips]);
    Color line = lips.a > 0 ? lips.darker(0.7f) : Color::hex(0x7A3A3A);
    Color inside = Color::hex(0x8E3B46), tongue = Color::hex(0xF08A8F);
    float mw = c.dir != 0 ? 3.2f : 4.6f;
    switch (c.p.mood) {
        case Mood::Happy:  // open D-shaped grin with a tongue
            r.pie({m.x, m.y - 1.8f}, mw + 0.6f, 0, PI, inside);
            r.pie({m.x, m.y + 1.6f}, mw * 0.55f, PI, 2 * PI, tongue);
            r.rect({m.x - mw - 0.6f, m.y - 2.6f, (mw + 0.6f) * 2, 1.8f}, lips.a > 0 ? lips : Color(1, 1, 1, 0.9f));
            break;
        case Mood::Worried:  // small wobbly frown
            r.arc({m.x, m.y + 3.2f}, mw * 0.8f, 1.8f, PI * 1.22f, PI * 1.78f, line);
            break;
        case Mood::Surprised:  // little "o"
            r.ellipse({m.x, m.y}, 2.6f, 3.2f, inside);
            r.ellipse({m.x, m.y + 1.2f}, 1.6f, 1.4f, tongue);
            break;
        case Mood::Content:
        default:
            if (lips.a > 0) {
                // Closed smile with coloured lips.
                r.pie({m.x, m.y - 1.6f}, mw, 0, PI, lips);
                r.arc({m.x, m.y - 2.6f}, mw - 0.6f, 1.3f, PI * 0.12f, PI * 0.88f, line);
            } else {
                r.arc({m.x, m.y - 3.2f}, mw, 2.f, PI * 0.18f, PI * 0.82f, line);
            }
            break;
    }
}

void drawAccessoryHead(Ctx& c, Vec2 hc) {
    Renderer& r = c.r;
    const Appearance& a = c.a;
    if (is(a, Category::Accessory, "acc.glasses") && !c.back) {
        Color f = Color::hex(0x3A3045);
        if (c.dir == 0) {
            r.ring({hc.x - 9.f, hc.y + 4}, 7.8f, 1.8f, f);
            r.ring({hc.x + 9.f, hc.y + 4}, 7.8f, 1.8f, f);
            r.line({hc.x - 1.5f, hc.y + 2}, {hc.x + 1.5f, hc.y + 2}, 1.6f, f);
        } else {
            r.ring({hc.x + c.dir * 11, hc.y + 4}, 7.6f, 1.8f, f);
            r.line({hc.x + c.dir * 3.4f, hc.y + 2}, {hc.x - c.dir * 18, hc.y}, 1.6f, f);
        }
    } else if (is(a, Category::Accessory, "acc.headband")) {
        r.arc({hc.x, hc.y + 2}, 22, 4, PI * 1.08f, PI * 1.92f, Color::hex(0xFF7AA8));
    } else if (is(a, Category::Accessory, "acc.catears")) {
        Color e = c.hair.darker(0.9f), in = Color::hex(0xFFB3C8);
        for (int side = -1; side <= 1; side += 2) {
            Vec2 b{hc.x + side * 13, hc.y - 18};
            r.triangle({b.x - 8, b.y + 4}, {b.x + 8, b.y + 4}, {b.x + side * 4, b.y - 14}, e);
            if (!c.back) r.triangle({b.x - 4, b.y + 2}, {b.x + 4, b.y + 2}, {b.x + side * 3, b.y - 8}, in);
        }
    } else if (is(a, Category::Accessory, "acc.crown")) {
        Color g = Color::hex(0xFFC83D);
        float y = hc.y - 26;
        r.rect({hc.x - 13, y, 26, 7}, g);
        for (int i = 0; i < 3; ++i) r.triangle({hc.x - 13 + i * 9.f, y}, {hc.x - 4 + i * 9.f, y}, {hc.x - 8.5f + i * 9.f, y - 9}, g);
        r.circle({hc.x, y + 3.5f}, 2, Color::hex(0xFF4D6D));
    }
}
}  // namespace

Facing facingFrom(Vec2 m, Facing current) {
    if (m.length() < 0.1f) return current;
    if (std::abs(m.x) > std::abs(m.y) * 1.1f) return m.x < 0 ? Facing::Left : Facing::Right;
    return m.y < 0 ? Facing::Up : Facing::Down;
}

void drawCharacter(Renderer& r, const Appearance& a, Vec2 feet, const Pose& pose, float scale) {
    if (pose.lift > 0 && !pose.seated) r.softShadow(feet, 19 * scale * a.scale * (1 - std::min(0.5f, pose.lift / 200)), 6 * scale * a.scale, 0.3f);
    r.pushTransform({feet.x, feet.y - pose.lift}, scale * a.scale);
    Ctx c{r,
          a,
          pose,
          pose.facing == Facing::Left ? -1 : pose.facing == Facing::Right ? 1 : 0,
          pose.facing == Facing::Up,
          Catalog::color(Category::Skin, a[Category::Skin]),
          Catalog::color(Category::HairColor, a[Category::HairColor], pose.time),
          Catalog::color(Category::TopColor, a[Category::TopColor]),
          Catalog::color(Category::BottomColor, a[Category::BottomColor]),
          Catalog::color(Category::ShoeColor, a[Category::ShoeColor])};

    float bob = pose.walking ? -std::abs(std::sin(pose.walkPhase)) * 2.f : std::sin(pose.time * 2.2f) * 0.6f;
    if (!pose.seated && pose.lift <= 0) r.softShadow({0, 0}, 19, 6, 0.3f);

    // Everything below is drawn into an outline layer, which gives the whole
    // figure one clean dark edge (the cozy "sprite" look).
    r.beginOutline({-50, -122, 100, 132});

    // A squash (after a bump or hit) pushes the head down a little.
    Vec2 hc{0, -74 + bob + pose.squash * 6};
    drawLegsAndShoes(c, bob);
    drawArms(c, bob, false);
    drawTorso(c, bob);
    drawArms(c, bob, true);

    if (!c.back) drawHairBack(c, hc);
    // Head, with a soft shade along the jaw and a warm highlight on the cheek.
    Vec2 headC{hc.x + c.dir * 2.f, hc.y};
    if (c.dir == 0) {
        r.circle({hc.x - 22, hc.y + 3}, 4.5f, c.skin.darker(0.92f));
        r.circle({hc.x + 22, hc.y + 3}, 4.5f, c.skin.darker(0.92f));
    }
    r.circle(headC, 22, c.skin.darker(0.9f));
    r.circle({headC.x - c.dir * 1.5f, headC.y - 2.f}, 20.5f, c.skin);
    r.radial({headC.x - 7 - c.dir * 3, headC.y - 6}, 12, 10, Color(1, 1, 1, 0.16f), Color(1, 1, 1, 0));
    if (c.dir != 0) r.circle({hc.x - c.dir * 4.f, hc.y + 3}, 4.5f, c.skin.darker(0.93f));
    if (!c.back) drawFace(c, hc);
    drawHairFront(c, hc);
    drawBrows(c, hc);
    if (c.back && (is(a, Category::HairStyle, "hair.ponytail") || is(a, Category::HairStyle, "hair.braids"))) drawHairBack(c, hc);
    // Glossy shine on the hair.
    if (!is(a, Category::HairStyle, "hair.mohawk")) {
        Color shine = c.hair.lighter(0.4f).withAlpha(0.55f);
        r.arc({hc.x - 2 - c.dir * 3.f, hc.y - 4}, 17, 3, PI * 1.18f, PI * 1.42f, shine);
        r.arc({hc.x - 2 - c.dir * 3.f, hc.y - 4}, 17, 2, PI * 1.5f, PI * 1.58f, shine);
    }
    drawAccessoryHead(c, hc);
    r.endOutline(Color::hex(0x3A2436, 0.92f), 2.2f);
    r.popTransform();
}
