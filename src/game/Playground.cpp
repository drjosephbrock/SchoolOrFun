#include "game/Playground.h"
#include "game/Ui.h"

void Walker2D::step(Vec2 dir, float speed, const Rect& b, float dt, float accel) {
    vel += (dir * speed - vel) * std::min(1.f, accel * dt);
    pos += vel * dt;
    pos.x = clampf(pos.x, b.x, b.x + b.w);
    pos.y = clampf(pos.y, b.y, b.y + b.h);
    moving = vel.length() > 20;
    if (moving) {
        phase += dt * (6 + vel.length() * 0.03f);
        facing = facingFrom(dir.length() > 0.1f ? dir : vel, facing);
    }
}

namespace Playground {

void drawBackdrop(Game& g, bool withEquipment) {
    Renderer& r = g.r;
    if (g.drawSprite("playground", {0, 0, Renderer::W, Renderer::H})) return;
    Scenery::playground(r, g.time);
    if (!withEquipment) return;
    Scenery::sandbox(r, {1000, 560, 220, 120});
}

bool resultsPanel(Game& g, const std::string& title, const std::string& line, int stars) {
    Renderer& r = g.r;
    r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.35f));
    Rect p{370, 170, 540, 380};
    Ui::panel(g, p);
    Ui::title(g, title, {640, p.y + 24}, 54, stars >= 2 ? Pal::Teal : Pal::Coral);
    g.fonts.body.drawWrapped(r, line, {p.x + 40, p.y + 100}, 22, p.w - 80, Pal::Ink, Align::Center);
    Ui::stars(g, {640, p.y + 220}, stars, 3, 32);
    return Ui::button(g, {640 - 130, p.y + p.h - 86, 260, 62}, "Back to class", {Pal::Coral});
}

void finishRecess(Game& g, const std::string& game, int stars) {
    g.day.recessStars = stars;
    g.day.recessGame = game;
    g.audio.play(Sfx::Bell);
    g.finishStep();
}
}  // namespace Playground
