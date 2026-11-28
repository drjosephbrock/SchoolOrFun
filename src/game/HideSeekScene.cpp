#include "game/Playground.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
enum class SpotKind { Bush, Tree, Slide, Shed, Tunnel, Table, Rock };

struct Spot {
    SpotKind kind;
    Vec2 pos;
    int hider = -1;
    float shake = 0;
};

struct Found { int id; Vec2 pos; float t; };

constexpr float kTime = 75.f;
const Rect kArea{60, 150, 1160, 530};

class HideSeekScene : public Scene {
public:
    explicit HideSeekScene(Game& g) : Scene(g) {
        spots_ = {
            {SpotKind::Bush, {170, 230}},  {SpotKind::Tree, {420, 260}},   {SpotKind::Slide, {700, 250}},
            {SpotKind::Shed, {1030, 270}}, {SpotKind::Bush, {250, 480}},   {SpotKind::Tunnel, {560, 450}},
            {SpotKind::Table, {850, 470}}, {SpotKind::Rock, {1110, 520}},  {SpotKind::Tree, {380, 640}},
            {SpotKind::Bush, {960, 660}},
        };
        std::vector<int> idx;
        for (size_t i = 0; i < spots_.size(); ++i) idx.push_back((int)i);
        Rng::shuffle(idx);
        for (int k = 0; k < kClassmateCount; ++k) spots_[idx[k]].hider = k;
        me_.pos = {640, 620};
        me_.facing = Facing::Up;
    }

    void update(float dt) override {
        if (over_) return;
        countdown_ -= dt;
        for (auto& s : spots_) s.shake = std::max(0.f, s.shake - dt);
        for (auto& f : found_) f.t += dt;
        if (giggleT_ > 0) giggleT_ -= dt;
        emptyT_ = std::max(0.f, emptyT_ - dt);
        if (countdown_ > 0) return;

        timeLeft_ -= dt;
        float speed = g.input.down(Action::Sprint) ? 280.f : 190.f;
        me_.step(g.input.moveVector(), speed, kArea, dt);

        near_ = -1;
        float bd = 90;
        for (size_t i = 0; i < spots_.size(); ++i) {
            float d = dist(spots_[i].pos, me_.pos);
            if (d < bd) { bd = d; near_ = (int)i; }
        }
        if (near_ >= 0 && g.input.pressed(Action::Interact)) peek(near_);

        // Hiders giggle now and then to give a hint.
        hintT_ -= dt;
        if (hintT_ <= 0) {
            std::vector<int> hidden;
            for (size_t i = 0; i < spots_.size(); ++i)
                if (spots_[i].hider >= 0 && !(spots_[i].hider == Sofia && Rng::chance(0.5f))) hidden.push_back((int)i);
            if (!hidden.empty()) {
                int s = Rng::pick(hidden);
                giggleAt_ = spots_[s].pos + Vec2{Rng::rangef(-70, 70), Rng::rangef(-110, -60)};
                giggleT_ = 1.6f;
                g.audio.play(Sfx::Giggle);
            }
            hintT_ = Rng::rangef(5.f, 8.f);
        }

        if (foundCount_ == kClassmateCount || timeLeft_ <= 0) {
            over_ = true;
            stars_ = foundCount_ >= 6 ? 3 : foundCount_ >= 4 ? 2 : foundCount_ >= 2 ? 1 : 0;
            g.audio.play(foundCount_ == kClassmateCount ? Sfx::Star : Sfx::Whistle);
        }
    }

    void draw() override {
        Renderer& r = g.r;
        Playground::drawBackdrop(g, false);
        DepthList dl;
        for (size_t i = 0; i < spots_.size(); ++i) {
            const Spot& s = spots_[i];
            dl.add(s.pos.y, [this, &s] { drawSpot(s); });
        }
        for (auto& f : found_) {
            dl.add(f.pos.y, [this, &f] {
                float hop = f.t < 0.5f ? -std::sin(f.t / 0.5f * PI) * 30 : 0;
                drawCharacter(g.r, Cast::classmate(f.id).look, f.pos + Vec2{0, hop}, {Facing::Down, 0, false, g.time + f.id}, 0.8f);
            });
        }
        dl.add(me_.pos.y, [this] { drawCharacter(g.r, g.save.look, me_.pos, me_.pose(g.time), 0.9f); });
        dl.flush();
        for (auto& f : found_)
            if (f.t < 1.8f) Ui::bubble(g, f.pos + Vec2{0, -95}, "You found me!", 160);

        if (giggleT_ > 0) {
            float a = std::min(1.f, giggleT_);
            g.fonts.display.draw(r, "hee hee!", giggleAt_, 24, Pal::Purple.withAlpha(a), Align::Center);
        }
        if (near_ >= 0 && countdown_ <= 0 && !over_) Ui::prompt(g, spots_[near_].pos + Vec2{0, -90}, "SPACE: Peek");

        // HUD
        Rect tb{440, 14, 400, 54};
        Ui::panel(g, tb, Pal::Paper, 16);
        int left = (int)std::ceil(std::max(0.f, timeLeft_));
        g.fonts.display.draw(r, std::to_string(left) + "s", {tb.x + 50, tb.y + 9}, 30, Pal::Ink, Align::Center);
        g.fonts.bold.draw(r, "Found " + std::to_string(foundCount_) + " of " + std::to_string(kClassmateCount), {tb.x + 240, tb.y + 14},
                          22, Pal::Ink, Align::Center);
        if (emptyT_ > 0) {
            g.fonts.bold.draw(r, "Nobody here...", {emptyAt_.x, emptyAt_.y - 120}, 20, Pal::Ink.withAlpha(std::min(1.f, emptyT_)), Align::Center);
        }

        if (countdown_ > 0) {
            r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.6f));
            int n = (int)std::ceil(countdown_);
            Ui::title(g, countdown_ > 3 ? "Close your eyes..." : std::to_string(n) + "...", {640, 300}, 70, Pal::Paper);
        }
        if (over_) {
            std::string line = foundCount_ == kClassmateCount ? "You found everyone! Super seeker!"
                                                              : "You found " + std::to_string(foundCount_) + " of " +
                                                                    std::to_string(kClassmateCount) + " friends.";
            if (Playground::resultsPanel(g, foundCount_ >= 4 ? "Great seeking!" : "Time's up!", line, stars_))
                Playground::finishRecess(g, "Hide and Seek", stars_);
        }
    }

private:
    void peek(int si) {
        Spot& s = spots_[si];
        s.shake = 0.5f;
        if (s.hider >= 0) {
            int id = s.hider;
            s.hider = -1;
            ++foundCount_;
            found_.push_back({id, s.pos + Vec2{60, 30}, 0});
            g.audio.play(Sfx::Correct);
            g.addFriendship(id, 30);
        } else {
            g.audio.play(Sfx::Whoosh);
            emptyT_ = 1.2f;
            emptyAt_ = s.pos;
        }
    }

    void drawSpot(const Spot& s) {
        Renderer& r = g.r;
        float dx = s.shake > 0 ? std::sin(s.shake * 50) * 4 : 0;
        Vec2 p = s.pos + Vec2{dx, 0};
        switch (s.kind) {
            case SpotKind::Bush: Scenery::bush(r, p, 1.3f, s.shake); break;
            case SpotKind::Tree: Scenery::tree(r, p, 1.0f, g.time); break;
            case SpotKind::Slide: Scenery::slide(r, p); break;
            case SpotKind::Shed: Scenery::shed(r, p); break;
            case SpotKind::Tunnel: Scenery::tunnel(r, p); break;
            case SpotKind::Table: Scenery::picnicTable(r, p); break;
            case SpotKind::Rock: Scenery::rock(r, p); break;
        }
    }

    std::vector<Spot> spots_;
    std::vector<Found> found_;
    Walker2D me_;
    int near_ = -1, foundCount_ = 0, stars_ = 0;
    float countdown_ = 4.f, timeLeft_ = kTime, hintT_ = 4.f;
    float giggleT_ = 0, emptyT_ = 0;
    Vec2 giggleAt_, emptyAt_;
    bool over_ = false;
};
}  // namespace

std::unique_ptr<Scene> makeHideSeekScene(Game& g) { return std::make_unique<HideSeekScene>(g); }
