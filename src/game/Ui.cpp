#include "game/Ui.h"

namespace Ui {

bool hovered(Game& g, const Rect& r) { return g.uiActive && r.contains(g.input.mouse()); }

bool button(Game& g, const Rect& r, const std::string& label, const ButtonStyle& st, bool enabled) {
    bool hov = enabled && hovered(g, r);
    bool down = hov && g.input.mouseDown();
    Color fill = enabled ? (hov ? st.fill.lighter(0.12f) : st.fill) : Color::hex(0xC9C2CF);
    float lift = down ? 0.f : 4.f;
    g.r.roundRect({r.x - 1.5f, r.y + 4 - lift - 1.5f, r.w + 3, r.h + lift + 3}, st.radius + 1.5f, fill.darker(0.5f).withAlpha(0.55f));
    g.r.roundRect({r.x, r.y + 4, r.w, r.h}, st.radius, fill.darker(0.7f));
    g.r.roundRectGradient({r.x, r.y + 4 - lift, r.w, r.h}, st.radius, fill.lighter(0.1f), fill.darker(0.94f));
    g.r.roundRect({r.x + 6, r.y + 4 - lift + 4, r.w - 12, r.h * 0.35f}, st.radius * 0.7f, Color(1, 1, 1, 0.14f));
    const Font& f = st.plain ? g.fonts.bold : g.fonts.display;
    auto lines = f.wrap(label, st.textSize, r.w - 20);
    float lh = f.lineHeight(st.textSize);
    float y = r.y + 4 - lift + (r.h - lh * lines.size()) * 0.5f;
    for (auto& l : lines) {
        f.draw(g.r, l, {r.x + r.w / 2, y}, st.textSize, enabled ? st.text : Color::hex(0x8D8496), Align::Center);
        y += lh;
    }
    if (hov && g.input.mousePressed()) {
        g.input.consumeClick();
        g.audio.play(Sfx::Click);
        return true;
    }
    return false;
}

void panel(Game& g, const Rect& r, Color fill, float radius) {
    g.r.roundRect({r.x + 3, r.y + 7, r.w, r.h}, radius, Pal::Shadow);
    g.r.roundRect(r, radius, fill);
    g.r.roundRectOutline(r, radius, 3, fill.darker(0.85f));
}

void stars(Game& g, Vec2 c, int filled, int max, float size) {
    float gap = size * 2.3f;
    float x0 = c.x - gap * (max - 1) * 0.5f;
    for (int i = 0; i < max; ++i) {
        Vec2 p{x0 + i * gap, c.y};
        g.r.star({p.x, p.y + 2}, size, size * 0.45f, Color(0, 0, 0, 0.2f));
        g.r.star(p, size, size * 0.45f, i < filled ? Pal::Gold : Color::hex(0xD8D0DE));
        if (i < filled) g.r.star({p.x - size * 0.15f, p.y - size * 0.15f}, size * 0.35f, size * 0.16f, Color(1, 1, 1, 0.6f));
    }
}

void hearts(Game& g, Vec2 left, int points, float size) {
    int full = points / 100, part = points % 100;
    for (int i = 0; i < 5; ++i) {
        Vec2 p{left.x + i * size * 1.35f + size * 0.5f, left.y + size * 0.5f};
        g.r.heart(p, size, Color::hex(0xE9DFF0));
        if (i < full) {
            g.r.heart(p, size, Pal::Pink);
        } else if (i == full && part > 0) {
            g.r.heart(p, size * (0.35f + 0.6f * part / 100.f), Pal::Pink.withAlpha(0.7f));
        }
    }
}

void meter(Game& g, const Rect& r, float f, Color fill, Color back) {
    f = clampf(f, 0, 1);
    g.r.roundRect(r, r.h / 2, back);
    if (f > 0.01f) g.r.roundRect({r.x, r.y, std::max(r.h, r.w * f), r.h}, r.h / 2, fill);
    g.r.roundRect({r.x + 4, r.y + 3, std::max(0.f, r.w * f - 8), r.h * 0.3f}, r.h * 0.15f, Color(1, 1, 1, 0.25f));
}

void title(Game& g, const std::string& text, Vec2 pos, float size, Color c, Align a) {
    g.fonts.display.draw(g.r, text, {pos.x + 2, pos.y + 4}, size, Color(0.15f, 0.08f, 0.2f, 0.35f), a);
    g.fonts.display.draw(g.r, text, pos, size, c, a);
}

bool iconButton(Game& g, Vec2 c, float rad, Color fill) {
    bool hov = g.uiActive && dist(g.input.mouse(), c) < rad;
    g.r.circle({c.x, c.y + 3}, rad, fill.darker(0.7f));
    g.r.circle(c, rad, hov ? fill.lighter(0.15f) : fill);
    if (hov && g.input.mousePressed()) {
        g.input.consumeClick();
        return true;
    }
    return false;
}

void prompt(Game& g, Vec2 pos, const std::string& text) {
    float size = 20, w = g.fonts.bold.measure(text, size) + 28;
    float bounce = std::sin(g.time * 5) * 3;
    Rect r{pos.x - w / 2, pos.y - 40 + bounce, w, 34};
    g.r.roundRect({r.x, r.y + 3, r.w, r.h}, 12, Pal::Shadow);
    g.r.roundRect(r, 12, Pal::Ink);
    g.r.triangle({pos.x - 7, r.y + r.h}, {pos.x + 7, r.y + r.h}, {pos.x, r.y + r.h + 8}, Pal::Ink);
    g.fonts.bold.draw(g.r, text, {pos.x, r.y + 3}, size, Pal::Paper, Align::Center);
}

void bubble(Game& g, Vec2 tail, const std::string& text, float maxWidth) {
    float size = 19;
    auto lines = g.fonts.body.wrap(text, size, maxWidth);
    float w = 0;
    for (auto& l : lines) w = std::max(w, g.fonts.body.measure(l, size));
    float lh = g.fonts.body.lineHeight(size);
    Rect r{tail.x - w / 2 - 14, tail.y - 14 - lh * lines.size() - 16, w + 28, lh * lines.size() + 16};
    r.x = clampf(r.x, 8, Renderer::W - r.w - 8);
    g.r.roundRect({r.x, r.y + 3, r.w, r.h}, 14, Pal::Shadow);
    g.r.roundRect(r, 14, Pal::Paper);
    g.r.triangle({tail.x - 8, r.y + r.h - 1}, {tail.x + 8, r.y + r.h - 1}, {tail.x, tail.y}, Pal::Paper);
    float y = r.y + 8;
    for (auto& l : lines) {
        g.fonts.body.draw(g.r, l, {r.x + 14, y}, size, Pal::Ink);
        y += lh;
    }
}
}  // namespace Ui
