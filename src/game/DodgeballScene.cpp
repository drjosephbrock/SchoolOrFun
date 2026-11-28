#include "game/Playground.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
const Rect kCourt{160, 130, 960, 560};
const float kMidY = kCourt.y + kCourt.h / 2;

struct Kid {
    int id;        // classmate id, or -1 for the Student
    int team;      // 0 = Student's team (bottom), 1 = other team (top)
    Walker2D w;
    bool out = false;
    int ball = -1;
    float holdT = 0, thinkT = 0;
    Vec2 wander;
    float flash = 0;
    float speed = 150;
};

struct Ball {
    Vec2 pos, vel;
    int holder = -1;
    int thrower = -1;  // kid index while flying
    bool flying = false;
};

class DodgeballScene : public Scene {
public:
    explicit DodgeballScene(Game& g) : Scene(g) {
        std::vector<int> ids{0, 1, 2, 3, 4, 5};
        Rng::shuffle(ids);
        auto addKid = [&](int id, int team, Vec2 pos) {
            Kid k{id, team};
            k.w.pos = pos;
            k.w.facing = team == 0 ? Facing::Up : Facing::Down;
            k.wander = pos;
            k.speed = id == Maya ? 175.f : id == Sofia ? 140.f : 155.f;
            k.speed += g.save.difficulty() * 4;
            kids_.push_back(k);
        };
        addKid(-1, 0, {640, kCourt.y + kCourt.h - 90});
        addKid(ids[0], 0, {420, kCourt.y + kCourt.h - 110});
        addKid(ids[1], 0, {860, kCourt.y + kCourt.h - 110});
        for (int i = 0; i < 3; ++i) addKid(ids[2 + i], 1, {420.f + i * 220, kCourt.y + 100});
        cheer_ = ids[5];
        for (int i = 0; i < 3; ++i) balls_.push_back({{440.f + i * 200, kMidY}, {0, 0}});
    }

    void update(float dt) override {
        if (over_) return;
        float sim = kids_[0].out ? dt * 2.f : dt;  // speed up once the Student is out
        t_ += dt;
        updateStudent(sim);
        for (size_t i = 1; i < kids_.size(); ++i) updateAI((int)i, sim);
        updateBalls(sim);
        for (auto& k : kids_) k.flash = std::max(0.f, k.flash - dt);

        int alive[2] = {0, 0};
        for (auto& k : kids_)
            if (!k.out) alive[k.team]++;
        if (alive[0] == 0 || alive[1] == 0 || t_ > 100) {
            over_ = true;
            won_ = alive[0] > alive[1] || (alive[0] == alive[1] && hits_ > 0);
            if (won_) stars_ = kids_[0].out ? 2 : 3;
            else stars_ = hits_ > 0 ? 1 : 0;
            g.audio.play(won_ ? Sfx::Star : Sfx::Whistle);
            for (auto& k : kids_) {
                if (k.id < 0) continue;
                g.addFriendship(k.id, k.team == 0 ? 40 : 15);
            }
            g.addFriendship(cheer_, 10, false);
        }
    }

    void draw() override {
        Renderer& r = g.r;
        Playground::drawBackdrop(g, false);
        Scenery::dirt(r, kCourt, 10);
        r.roundRectOutline(kCourt, 10, 6, Color(1, 1, 1, 0.85f));
        r.rect({kCourt.x, kMidY - 3, kCourt.w, 6}, Color(1, 1, 1, 0.85f));
        r.ring({640, kMidY}, 60, 5, Color(1, 1, 1, 0.6f));

        DepthList dl;
        for (size_t i = 0; i < kids_.size(); ++i) {
            const Kid& k = kids_[i];
            dl.add(k.w.pos.y, [this, &k] {
                const Appearance& a = k.id < 0 ? g.save.look : Cast::classmate(k.id).look;
                Pose p = k.w.pose(g.time);
                p.squash = k.flash > 0 ? 1.f : 0.f;
                drawCharacter(g.r, a, k.w.pos, p, 0.85f);
                if (k.out) g.fonts.bold.draw(g.r, "OUT", {k.w.pos.x, k.w.pos.y - 105}, 16, Pal::Red, Align::Center);
                if (k.id < 0 && !k.out)
                    g.r.triangle({k.w.pos.x - 8, k.w.pos.y - 112}, {k.w.pos.x + 8, k.w.pos.y - 112}, {k.w.pos.x, k.w.pos.y - 100}, Pal::Gold);
            });
        }
        for (auto& b : balls_) {
            Vec2 p = b.holder >= 0 ? kids_[b.holder].w.pos + Vec2{14, -38} : b.pos;
            float lift = b.flying ? 26.f : 0.f;
            dl.add(p.y + (b.holder >= 0 ? 1.f : 0.f), [this, p, lift] {
                g.r.softShadow({p.x, p.y + (lift > 0 ? 6.f : 4.f)}, 11, 4, lift > 0 ? 0.18f : 0.3f);
                Scenery::ball(g.r, {p.x, p.y - lift * 0.4f - 10}, 12, Pal::Red);
            });
        }
        // Cheering classmate on the sideline
        Vec2 cp{1180, 420 + std::abs(std::sin(g.time * 6)) * -10};
        dl.add(cp.y, [this, cp] { drawCharacter(g.r, Cast::classmate(cheer_).look, cp, {Facing::Left, 0, false, g.time}, 0.8f); });
        dl.flush();

        // Aim line
        const Kid& me = kids_[0];
        if (me.ball >= 0 && !me.out && !over_) {
            Vec2 from = me.w.pos + Vec2{0, -30};
            Vec2 dir = (g.input.mouse() - from).normalized();
            for (int i = 1; i < 8; ++i) r.circle(from + dir * (i * 22.f), 4, Color(1, 1, 1, 0.7f - i * 0.07f));
        }
        if (me.out && !over_) {
            r.roundRect({390, 20, 500, 54}, 16, Pal::Ink.withAlpha(0.85f));
            g.fonts.bold.draw(r, "You're out! Cheer on your team!", {640, 33}, 24, Pal::Paper, Align::Center);
        } else if (t_ < 5 && !over_) {
            r.roundRect({290, 20, 700, 54}, 16, Pal::Ink.withAlpha(0.85f));
            g.fonts.bold.draw(r, "Walk over a ball to grab it. Aim with the mouse and click to throw!", {640, 35}, 20, Pal::Paper, Align::Center);
        }
        g.fonts.display.draw(r, "Hits: " + std::to_string(hits_), {30, 140}, 28, Pal::Paper);
        g.fonts.display.draw(r, "Lives", {30, 180}, 24, Pal::Paper);
        for (int i = 0; i < 2; ++i) r.heart({44.f + i * 30, 228}, 22, i < lives_ && !kids_[0].out ? Pal::Pink : Color(1, 1, 1, 0.4f));

        if (over_) {
            std::string line = won_ ? "Your team won! " : "The other team won this time. ";
            line += "You hit " + std::to_string(hits_) + (hits_ == 1 ? " player." : " players.");
            if (Playground::resultsPanel(g, won_ ? "You win!" : "Good game!", line, stars_))
                Playground::finishRecess(g, "Dodgeball", stars_);
        }
    }

private:
    Rect half(int team) const {
        if (team == 0) return {kCourt.x + 20, kMidY + 22, kCourt.w - 40, kCourt.h / 2 - 40};
        return {kCourt.x + 20, kCourt.y + 30, kCourt.w - 40, kCourt.h / 2 - 52};
    }

    void sendOut(int ki) {
        Kid& k = kids_[ki];
        k.out = true;
        k.flash = 0.5f;
        if (k.ball >= 0) {
            balls_[k.ball].holder = -1;
            balls_[k.ball].pos = k.w.pos;
            k.ball = -1;
        }
    }

    void moveOut(Kid& k, float dt) {
        // Walk to the sideline and wait there.
        float x = k.team == 0 ? 90.f : 1190.f;
        float y = k.team == 0 ? 600.f - (k.id + 1) * 40.f : 220.f + (k.id + 1) * 40.f;
        Vec2 to{x, y};
        Vec2 d = to - k.w.pos;
        k.w.step(d.length() > 8 ? d.normalized() : Vec2{0, 0}, 160, {40, 120, 1200, 580}, dt);
    }

    void updateStudent(float dt) {
        Kid& k = kids_[0];
        if (k.out) {
            moveOut(k, dt);
            return;
        }
        float speed = g.input.down(Action::Sprint) ? 270.f : 190.f;
        k.w.step(g.input.moveVector(), speed, half(0), dt);
        if (k.ball < 0) tryPickup(0);
        else if (g.input.mousePressed()) {
            g.input.consumeClick();
            throwBall(0, g.input.mouse(), 620);
        }
    }

    void tryPickup(int ki) {
        Kid& k = kids_[ki];
        for (size_t b = 0; b < balls_.size(); ++b) {
            Ball& ball = balls_[b];
            if (ball.holder >= 0 || ball.flying) continue;
            if (dist(ball.pos, k.w.pos) < 30) {
                ball.holder = ki;
                ball.vel = {0, 0};
                k.ball = (int)b;
                k.holdT = 0;
                g.audio.play(Sfx::Pickup);
                return;
            }
        }
    }

    void throwBall(int ki, Vec2 target, float speed) {
        Kid& k = kids_[ki];
        Ball& b = balls_[k.ball];
        Vec2 from = k.w.pos + Vec2{0, -10};
        Vec2 dir = (target - from).normalized();
        if (dir.length() < 0.1f) dir = {0, k.team == 0 ? -1.f : 1.f};
        b.holder = -1;
        b.pos = from;
        b.vel = dir * speed;
        b.flying = true;
        b.thrower = ki;
        k.ball = -1;
        g.audio.play(Sfx::Throw);
    }

    void updateAI(int ki, float dt) {
        Kid& k = kids_[ki];
        if (k.out) {
            moveOut(k, dt);
            return;
        }
        Rect area = half(k.team);
        Vec2 dir{0, 0};

        // Dodge incoming balls.
        for (auto& b : balls_) {
            if (!b.flying || kids_[b.thrower].team == k.team) continue;
            Vec2 to = k.w.pos - b.pos;
            if (to.length() < 230 && (b.vel.x * to.x + b.vel.y * to.y) > 0) {
                Vec2 side{-b.vel.y, b.vel.x};
                side = side.normalized();
                if (side.x * to.x + side.y * to.y < 0) side = side * -1.f;
                if (Rng::chance(0.85f)) dir = side;  // usually react in time
            }
        }

        if (dir.length() < 0.1f) {
            if (k.ball >= 0) {
                k.holdT += dt;
                if (t_ > 3.f && k.holdT > 0.9f + (k.id % 3) * 0.3f) {
                    std::vector<int> targets;
                    for (size_t i = 0; i < kids_.size(); ++i)
                        if (!kids_[i].out && kids_[i].team != k.team) targets.push_back((int)i);
                    if (!targets.empty()) {
                        int t = Rng::pick(targets);
                        Vec2 aim = kids_[t].w.pos + kids_[t].w.vel * 0.35f + Vec2{Rng::rangef(-45, 45), -10};
                        throwBall(ki, aim, 470 + g.save.difficulty() * 15.f);
                    }
                }
                dir = Vec2{0, k.team == 0 ? -1.f : 1.f} * 0.3f;  // step toward the line
            } else {
                // Go for the nearest free ball on our side.
                int best = -1;
                float bd = 1e9f;
                for (size_t b = 0; b < balls_.size(); ++b) {
                    const Ball& ball = balls_[b];
                    if (ball.holder >= 0 || ball.flying || !area.contains(ball.pos)) continue;
                    float d = dist(ball.pos, k.w.pos);
                    if (d < bd) { bd = d; best = (int)b; }
                }
                if (best >= 0) {
                    dir = (balls_[best].pos - k.w.pos).normalized();
                } else {
                    k.thinkT -= dt;
                    if (k.thinkT <= 0) {
                        k.wander = {Rng::rangef(area.x, area.x + area.w), Rng::rangef(area.y, area.y + area.h)};
                        k.thinkT = Rng::rangef(0.8f, 2.0f);
                    }
                    Vec2 d = k.wander - k.w.pos;
                    if (d.length() > 10) dir = d.normalized() * 0.6f;
                }
            }
        }
        k.w.step(dir, k.speed, area, dt);
        if (k.ball < 0) tryPickup(ki);
    }

    void updateBalls(float dt) {
        for (auto& b : balls_) {
            if (b.holder >= 0) continue;
            b.pos += b.vel * dt;
            if (b.flying) {
                for (size_t i = 0; i < kids_.size(); ++i) {
                    Kid& k = kids_[i];
                    if (k.out || k.team == kids_[b.thrower].team) continue;
                    if (dist(b.pos, k.w.pos + Vec2{0, -30}) < 34) {
                        if (i == 0 && lives_ > 1) {
                            --lives_;
                            k.flash = 0.5f;
                            g.audio.play(Sfx::Bump);
                            g.toast("Ouch! One more hit and you're out!", Pal::Coral);
                            b.vel = b.vel * -0.25f;
                            b.flying = false;
                            break;
                        }
                        sendOut((int)i);
                        g.audio.play(Sfx::Hit);
                        if (b.thrower == 0) {
                            ++hits_;
                            g.toast("Hit! " + Cast::classmate(k.id).name + " is out!", Pal::Teal);
                        }
                        if (i == 0) g.toast("You got hit!", Pal::Coral);
                        b.vel = b.vel * -0.25f;
                        b.flying = false;
                        break;
                    }
                }
                if (b.flying && b.vel.length() < 200) b.flying = false;
                b.vel *= std::pow(0.55f, dt);
            } else {
                b.vel *= std::pow(0.08f, dt);
            }
            // Bounce off the court edges.
            if (b.pos.x < kCourt.x + 12 || b.pos.x > kCourt.x + kCourt.w - 12) {
                b.vel.x = -b.vel.x * 0.5f;
                b.pos.x = clampf(b.pos.x, kCourt.x + 12, kCourt.x + kCourt.w - 12);
                b.flying = false;
            }
            if (b.pos.y < kCourt.y + 12 || b.pos.y > kCourt.y + kCourt.h - 12) {
                b.vel.y = -b.vel.y * 0.5f;
                b.pos.y = clampf(b.pos.y, kCourt.y + 12, kCourt.y + kCourt.h - 12);
                b.flying = false;
            }
            // Balls resting on the center line get nudged to one side.
            if (!b.flying && std::abs(b.pos.y - kMidY) < 22 && b.vel.length() < 30) b.pos.y += (b.pos.x <= 640 ? 24.f : -24.f);
        }
    }

    std::vector<Kid> kids_;
    std::vector<Ball> balls_;
    int cheer_ = 0;
    float t_ = 0;
    int hits_ = 0, stars_ = 0, lives_ = 2;
    bool over_ = false, won_ = false;
};
}  // namespace

std::unique_ptr<Scene> makeDodgeballScene(Game& g) { return std::make_unique<DodgeballScene>(g); }
