#include "game/CharacterArt.h"
#include "game/Scenery.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
class TitleScene : public Scene {
public:
    explicit TitleScene(Game& g) : Scene(g) {}
    bool pausable() const override { return false; }

    void update(float dt) override {
        t_ += dt;
        for (int i = 0; i < kClassmateCount; ++i) {
            walkers_[i] += dt * (40 + i * 6);
            if (walkers_[i] > 1500) walkers_[i] -= 1700;
        }
    }

    void draw() override {
        Renderer& r = g.r;
        if (!g.drawSprite("title_background", {0, 0, Renderer::W, Renderer::H})) {
            Scenery::sky(r, {0, 0, Renderer::W, 470}, g.time);
            // Rolling hills in the distance
            for (int i = 0; i < 7; ++i)
                r.ellipse({i * 220.f - 40, 480}, 200, 90 + (i % 3) * 22, Color::hex(0xA6D69A).lerpTo(Color::hex(0xC9E6F2), 0.35f));
            for (int i = 0; i < 6; ++i) r.ellipse({i * 260.f + 90, 490}, 220, 70 + (i % 2) * 24, Color::hex(0x8FCB7E));
            Scenery::grass(r, {0, 470, Renderer::W, 250}, g.time);
            // Sidewalk with paving joints, and a path up to the door
            Rect walk{0, 560, Renderer::W, 70};
            r.rectGradient(walk, Color::hex(0xEDE0C6), Color::hex(0xDDCCAA));
            r.pattern(Pattern::Speckle, walk, {140, 140}, Color(0.4f, 0.35f, 0.3f, 0.45f));
            for (float x = 0; x < Renderer::W; x += 80) r.rect({x, walk.y, 2, walk.h}, Color::hex(0xCDBB98));
            r.rect({0, walk.y, Renderer::W, 4}, Color::hex(0xD5C09C));
            r.rect({0, walk.y + walk.h - 3, Renderer::W, 3}, Color::hex(0xC4AF8A));
            r.quad({600, 500}, {680, 500}, {700, 560}, {580, 560}, Color::hex(0xE4D4B4));
            Scenery::schoolBuilding(r, {640, 500}, 1.0f);
            Scenery::tree(r, {150, 520}, 1.2f, g.time);
            Scenery::tree(r, {1130, 515}, 1.1f, g.time);
            Scenery::bush(r, {330, 520}, 0.9f);
            Scenery::bush(r, {950, 520}, 0.9f);
        }
        DepthList dl;
        for (int i = 0; i < kClassmateCount; ++i) {
            bool rightward = i % 2 == 0;
            float x = rightward ? walkers_[i] - 100 : Renderer::W + 100 - walkers_[i];
            float y = 590 + (i % 3) * 14;
            dl.add(y, [this, i, x, y, rightward] {
                Pose p{rightward ? Facing::Right : Facing::Left, walkers_[i] * 0.12f, true, g.time};
                drawCharacter(g.r, Cast::classmate(i).look, {x, y}, p, 0.75f);
            });
        }
        dl.flush();

        // Logo
        float bob = std::sin(t_ * 2) * 6;
        Ui::title(g, "School", {470, 40 + bob}, 110, Pal::Coral);
        Ui::title(g, "or", {688, 78 + bob}, 60, Pal::Purple);
        Ui::title(g, "Fun!", {820, 40 + bob}, 110, Pal::Teal);
        g.r.star({1020, 70 + bob}, 26, 11, Pal::Gold, t_);

        if (confirmReset_) {
            Ui::panel(g, {390, 200, 500, 300});
            g.fonts.display.draw(r, "Start over?", {640, 225}, 44, Pal::Ink, Align::Center);
            g.fonts.body.drawWrapped(r, "Your Star Bank, unlocked items, and friendships will be reset.", {430, 290}, 22, 420,
                                     Pal::InkSoft, Align::Center);
            if (Ui::button(g, {430, 400, 200, 64}, "Yes, restart", {Pal::Coral})) {
                if (!g.scripted()) SaveFile::erase();
                g.startNewGame();
            }
            if (Ui::button(g, {650, 400, 200, 64}, "Never mind", {Pal::Teal})) confirmReset_ = false;
            return;
        }

        bool hasSave = SaveFile::exists();
        float y = 640;
        if (hasSave) {
            if (Ui::button(g, {380, y, 260, 64}, "Continue: Day " + std::to_string(g.save.dayNumber), {Pal::Teal}))
                g.continueGame();
            if (Ui::button(g, {660, y, 240, 64}, "New Game", {Pal::Purple})) confirmReset_ = true;
        } else {
            if (Ui::button(g, {520, y, 240, 64}, "Start!", {Pal::Teal, Pal::Paper, 32})) g.startNewGame();
        }
    }

private:
    float t_ = 0;
    float walkers_[kClassmateCount] = {0, 300, 600, 900, 1200, 1450};
    bool confirmReset_ = false;
};
}  // namespace

std::unique_ptr<Scene> makeTitleScene(Game& g) { return std::make_unique<TitleScene>(g); }
