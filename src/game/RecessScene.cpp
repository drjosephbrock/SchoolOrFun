// Recess hub: the Student walks up to the group playing the Playground Game they want.
#include "game/Playground.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
struct Zone {
    const char* name;
    Vec2 center;
    float radius;
    std::vector<int> kids;
    const char* invite;
};

class RecessScene : public Scene {
public:
    explicit RecessScene(Game& g) : Scene(g) {
        player_.pos = {640, 650};
        player_.facing = Facing::Up;
        zones_ = {
            {"Dodgeball", {260, 400}, 150, {Maya, Jayden}, "We need one more for dodgeball!"},
            {"Tag", {640, 330}, 120, {Leo, Priya}, "Tag, anyone? I'm fast!"},
            {"Hide and Seek", {1020, 400}, 140, {Sofia, Theo}, "Want to be the seeker?"},
        };
    }

    void update(float dt) override {
        Vec2 move = g.input.moveVector();
        float speed = g.input.down(Action::Sprint) ? 290.f : 190.f;
        player_.step(move, speed, {40, 140, 1200, 560}, dt);
        near_ = -1;
        for (size_t i = 0; i < zones_.size(); ++i)
            if (dist(player_.pos, zones_[i].center) < zones_[i].radius) near_ = (int)i;
        if (near_ >= 0 && g.input.pressed(Action::Interact)) start(near_);
    }

    void draw() override {
        Renderer& r = g.r;
        Playground::drawBackdrop(g, true);
        // Dodgeball court
        Rect court{130, 280, 260, 240};
        Scenery::dirt(r, court, 10);
        r.roundRectOutline(court, 6, 4, Color(1, 1, 1, 0.75f));
        r.rect({court.x, court.y + court.h / 2 - 2, court.w, 4}, Color(1, 1, 1, 0.75f));
        r.softShadow({230, 405}, 12, 4);
        r.softShadow({300, 420}, 12, 4);
        Scenery::ball(r, {230, 395}, 12, Pal::Red);
        Scenery::ball(r, {300, 410}, 12, Pal::Red);
        // Tag cones
        for (int i = 0; i < 4; ++i) Scenery::cone(r, {560 + (i % 2) * 160.f, 250 + (i / 2) * 150.f});
        DepthList dl;
        Scenery::tree(r, {1020, 330}, 1.1f, g.time);
        for (size_t zi = 0; zi < zones_.size(); ++zi) {
            const Zone& z = zones_[zi];
            for (size_t k = 0; k < z.kids.size(); ++k) {
                Vec2 p = z.center + Vec2{k == 0 ? -50.f : 50.f, 20.f + std::sin(g.time * 3 + k) * 3};
                int id = z.kids[k];
                dl.add(p.y, [this, p, id] {
                    Facing f = player_.pos.x < p.x - 40 ? Facing::Left : player_.pos.x > p.x + 40 ? Facing::Right : Facing::Down;
                    drawCharacter(g.r, Cast::classmate(id).look, p, {f, 0, false, g.time + id}, 0.9f);
                });
            }
        }
        dl.add(player_.pos.y, [this] { drawCharacter(g.r, g.save.look, player_.pos, player_.pose(g.time), 0.95f); });
        dl.flush();

        for (size_t zi = 0; zi < zones_.size(); ++zi) {
            const Zone& z = zones_[zi];
            Ui::title(g, z.name, {z.center.x, z.center.y - 175}, 30, Pal::Paper);
            if ((int)zi == near_) {
                Ui::bubble(g, z.center + Vec2{-50, -110}, z.invite, 200);
                Ui::prompt(g, player_.pos + Vec2{0, -110}, "SPACE: Play " + std::string(z.name));
                Rect pr{player_.pos.x - 130, player_.pos.y - 152, 260, 36};
                if (Ui::hovered(g, pr) && g.input.mousePressed()) start((int)zi);
            }
        }
        Rect hint{330, 650, 620, 50};
        r.roundRect(hint, 14, Pal::Ink.withAlpha(0.8f));
        g.fonts.bold.draw(r, "Walk up to a group of kids to join their game!", {640, hint.y + 13}, 20, Pal::Paper, Align::Center);
    }

private:
    void start(int zone) {
        g.audio.play(Sfx::Whistle);
        if (zone == 0) g.changeScene(makeDodgeballScene(g), "Dodgeball!", "Click to throw - dodge the red balls!");
        if (zone == 1) g.changeScene(makeTagScene(g), "Tag!", "Don't be 'It' for long! Shift to sprint.");
        if (zone == 2) g.changeScene(makeHideSeekScene(g), "Hide and Seek!", "You're the seeker. SPACE to peek!");
    }

    Walker2D player_;
    std::vector<Zone> zones_;
    int near_ = -1;
};
}  // namespace

std::unique_ptr<Scene> makeRecessScene(Game& g) { return std::make_unique<RecessScene>(g); }
