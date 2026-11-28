#include "game/Playground.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
const Rect kField{60, 150, 1160, 530};
constexpr float kGameLength = 60.f;

struct Runner {
    int id;  // -1 = Student
    Walker2D w;
    float speed;
    Vec2 wander;
    float thinkT = 0;
};

class TagScene : public Scene {
public:
    explicit TagScene(Game& g) : Scene(g) {
        Runner me{-1};
        me.w.pos = {640, 600};
        me.speed = 190;
        runners_.push_back(me);
        for (int i = 0; i < kClassmateCount; ++i) {
            Runner r{i};
            float ang = i * 2 * PI / (float)kClassmateCount;
            r.w.pos = {640 + std::cos(ang) * 380, 410 + std::sin(ang) * 200};
            r.speed = (i == Maya ? 182.f : i == Sofia ? 150.f : 165.f) + g.save.difficulty() * 3;
            r.wander = r.w.pos;
            runners_.push_back(r);
        }
        it_ = 1 + Rng::range(0, kClassmateCount - 1);
        freezeT_ = 2.f;
    }

    void update(float dt) override {
        if (over_) return;
        t_ += dt;
        if (it_ == 0) itTime_ += dt;
        freezeT_ = std::max(0.f, freezeT_ - dt);
        noTagBackT_ = std::max(0.f, noTagBackT_ - dt);

        // Student
        Runner& me = runners_[0];
        bool sprint = g.input.down(Action::Sprint) && stamina_ > 0.05f && g.input.moveVector().length() > 0;
        stamina_ = clampf(stamina_ + (sprint ? -dt / 2.4f : dt / 3.0f), 0, 1);
        float speed = (it_ == 0 && freezeT_ > 0) ? 0.f : sprint ? 290.f : me.speed;
        me.w.step(g.input.moveVector(), speed, kField, dt);

        for (size_t i = 1; i < runners_.size(); ++i) updateAI((int)i, dt);

        // Tagging
        if (freezeT_ <= 0) {
            Runner& itR = runners_[it_];
            for (size_t i = 0; i < runners_.size(); ++i) {
                if ((int)i == it_ || ((int)i == lastIt_ && noTagBackT_ > 0)) continue;
                if (dist(runners_[i].w.pos, itR.w.pos) < 34) {
                    tag(it_, (int)i);
                    break;
                }
            }
        }
        if (t_ >= kGameLength) {
            over_ = true;
            stars_ = itTime_ <= 8 ? 3 : itTime_ <= 20 ? 2 : 1;
            for (int i = 0; i < kClassmateCount; ++i) g.addFriendship(i, 10, false);
            g.audio.play(Sfx::Whistle);
        }
    }

    void draw() override {
        Renderer& r = g.r;
        Playground::drawBackdrop(g, true);
        r.roundRectOutline({kField.x - 20, kField.y - 30, kField.w + 40, kField.h + 60}, 20, 5, Color(1, 1, 1, 0.6f));
        DepthList dl;
        for (size_t i = 0; i < runners_.size(); ++i) {
            const Runner& rn = runners_[i];
            dl.add(rn.w.pos.y, [this, &rn, i] {
                if ((int)i == it_) {
                    g.r.ellipse(rn.w.pos, 30, 10, Pal::Red.withAlpha(0.45f + 0.2f * std::sin(g.time * 8)));
                }
                const Appearance& a = rn.id < 0 ? g.save.look : Cast::classmate(rn.id).look;
                drawCharacter(g.r, a, rn.w.pos, rn.w.pose(g.time), 0.85f);
                if ((int)i == it_) {
                    g.r.roundRect({rn.w.pos.x - 20, rn.w.pos.y - 118, 40, 24}, 8, Pal::Red);
                    g.fonts.display.draw(g.r, "IT", {rn.w.pos.x, rn.w.pos.y - 120}, 20, Pal::Paper, Align::Center);
                } else if (rn.id < 0) {
                    g.r.triangle({rn.w.pos.x - 8, rn.w.pos.y - 112}, {rn.w.pos.x + 8, rn.w.pos.y - 112}, {rn.w.pos.x, rn.w.pos.y - 100}, Pal::Gold);
                }
            });
        }
        dl.flush();

        // HUD
        Rect tb{440, 14, 400, 54};
        Ui::panel(g, tb, Pal::Paper, 16);
        int left = (int)std::ceil(std::max(0.f, kGameLength - t_));
        g.fonts.display.draw(r, std::to_string(left) + "s", {tb.x + 50, tb.y + 9}, 30, Pal::Ink, Align::Center);
        std::string status = it_ == 0 ? (freezeT_ > 0 ? "You're IT! Count to 2..." : "You're IT! Tag someone!")
                                      : Cast::classmate(runners_[it_].id).name + " is IT - run!";
        g.fonts.bold.draw(r, status, {tb.x + 230, tb.y + 14}, 20, it_ == 0 ? Pal::Red : Pal::Ink, Align::Center);
        g.fonts.bold.draw(r, "Sprint", {40, 640}, 18, Pal::Paper);
        Ui::meter(g, {40, 664, 180, 16}, stamina_, Pal::Gold);

        if (over_) {
            char buf[96];
            std::snprintf(buf, sizeof buf, "You were IT for %.0f seconds and tagged %d %s.", itTime_, tagsMade_,
                          tagsMade_ == 1 ? "kid" : "kids");
            if (Playground::resultsPanel(g, "Time's up!", buf, stars_)) Playground::finishRecess(g, "Tag", stars_);
        }
    }

private:
    void tag(int from, int to) {
        lastIt_ = from;
        it_ = to;
        noTagBackT_ = 2.0f;
        freezeT_ = 1.2f;
        g.audio.play(Sfx::Pop);
        if (from == 0) {
            ++tagsMade_;
            g.addFriendship(runners_[to].id, 25);
            g.toast("You tagged " + Cast::classmate(runners_[to].id).name + "!", Pal::Teal);
        } else if (to == 0) {
            g.addFriendship(runners_[from].id, 10, false);
            g.toast(Cast::classmate(runners_[from].id).name + " tagged you! You're IT!", Pal::Coral);
        }
    }

    void updateAI(int i, float dt) {
        Runner& rn = runners_[i];
        Vec2 dir{0, 0};
        float speed = rn.speed;
        if (i == it_) {
            if (freezeT_ > 0) {
                speed = 0;
            } else {
                int best = -1;
                float bd = 1e9f;
                for (size_t j = 0; j < runners_.size(); ++j) {
                    if ((int)j == i || ((int)j == lastIt_ && noTagBackT_ > 0)) continue;
                    float d = dist(runners_[j].w.pos, rn.w.pos);
                    if (runners_[j].id < 0) d *= 0.85f;  // a little extra interest in the Student
                    if (d < bd) { bd = d; best = (int)j; }
                }
                if (best >= 0) {
                    Vec2 target = runners_[best].w.pos + runners_[best].w.vel * 0.25f;
                    dir = (target - rn.w.pos).normalized();
                }
                speed *= 1.05f;
            }
        } else {
            Vec2 away = rn.w.pos - runners_[it_].w.pos;
            if (away.length() < 230) {
                dir = away.normalized();
                // Steer away from walls so runners don't get cornered.
                if (rn.w.pos.x < kField.x + 80) dir.x += 1;
                if (rn.w.pos.x > kField.x + kField.w - 80) dir.x -= 1;
                if (rn.w.pos.y < kField.y + 60) dir.y += 1;
                if (rn.w.pos.y > kField.y + kField.h - 60) dir.y -= 1;
                dir = dir.normalized();
            } else {
                rn.thinkT -= dt;
                if (rn.thinkT <= 0) {
                    rn.wander = {Rng::rangef(kField.x, kField.x + kField.w), Rng::rangef(kField.y, kField.y + kField.h)};
                    rn.thinkT = Rng::rangef(1, 2.5f);
                }
                Vec2 d = rn.wander - rn.w.pos;
                if (d.length() > 10) dir = d.normalized();
                speed *= 0.5f;
            }
        }
        rn.w.step(dir, speed, kField, dt, 8.f);
    }

    std::vector<Runner> runners_;
    int it_ = 1, lastIt_ = -1, tagsMade_ = 0, stars_ = 0;
    float t_ = 0, itTime_ = 0, freezeT_ = 0, noTagBackT_ = 0, stamina_ = 1;
    bool over_ = false;
};
}  // namespace

std::unique_ptr<Scene> makeTagScene(Game& g) { return std::make_unique<TagScene>(g); }
