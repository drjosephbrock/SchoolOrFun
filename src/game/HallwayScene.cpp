#include "game/CharacterArt.h"
#include "game/Scenery.h"
#include "game/Scenes.h"
#include "game/Ui.h"

// The Hallway Run, as a side-scroller: the hallway runs left to right, the
// lockers line the back wall, and the player walks along the floor toward the
// next door, jumping over things in the way.
namespace {
constexpr float kCeiling = 56;      // bottom of the ceiling strip
constexpr float kLockerTop = 296;   // lockers fill the wall from here...
constexpr float kFloorTop = 470;    // ...down to the floor
constexpr float kLane = 604;        // y of the player's feet
constexpr float kWalk = 230, kSprint = 400;
constexpr float kGravity = 2300, kJump = 730;  // about 115px high
constexpr float kStartX = 220;

enum class ObKind { Bucket, Books, Backpack };
struct Obstacle { ObKind kind; float x, w, h; };
struct Puddle { float x0, x1; };
struct Ball { float x, minX, maxX, speed, spin = 0; };
struct Crosser {  // a kid walking across the hall (from a door to the front and back)
    Appearance look;
    float x, y, speed, wait, phase = 0;
};
struct Stroller { Appearance look; float x, speed, phase = 0; };  // background kids, no collision
struct Monitor { float x, minX, maxX, speed; float cooldown = 0, sayT = 0, phase = 0; };
struct Pickup { float x, h; bool taken = false; };

class HallwayScene : public Scene {
public:
    HallwayScene(Game& g, int run) : Scene(g), run_(run) {
        length_ = 3400.f + run * 500.f;
        limit_ = 30.f + run * 4.f;
        timeLeft_ = limit_;
        doorX_ = length_ - 260;
        px_ = kStartX;
        build();
        const auto& sched = daySchedule();
        nextIsClass_ = sched[g.day.step + 1].kind == PeriodKind::Class;
    }

    void update(float dt) override {
        t_ += dt;
        if (left_) return;
        updateBackground(dt);
        if (done_) {
            doneT_ += dt;
            if (doneT_ > 2.2f) {
                g.day.hallwayStars[run_] = stars_;
                if (tardy_ && nextIsClass_) g.day.pendingTardy = true;
                g.finishStep();
                left_ = true;  // finishStep starts a transition; don't repeat it
            }
            return;
        }

        timeLeft_ -= dt;
        if (timeLeft_ <= 0) {
            timeLeft_ = 0;
            tardy_ = true;
            stars_ = 0;
            finish();
            g.audio.play(Sfx::Bell);
            return;
        }

        updatePlayer(dt);
        updateHazards(dt);

        for (auto& p : pickups_) {
            if (!p.taken && std::abs(p.x - px_) < 32 && std::abs(lift_ + 50 - p.h) < 56) {
                p.taken = true;
                timeLeft_ = std::min(limit_, timeLeft_ + 2.f);
                ++collected_;
                g.audio.play(Sfx::Pickup);
                floaters_.push_back({{p.x, kLane - p.h}, 0});
            }
        }
        for (auto& f : floaters_) f.t += dt;
        std::erase_if(floaters_, [](const Floater& f) { return f.t > 1; });

        if (px_ > doorX_ - 30) {
            stars_ = hallwayStars(timeLeft_, limit_);
            finish();
            g.audio.play(Sfx::Star);
        }
        camX_ = clampf(px_ - 420, 0, length_ - Renderer::W);
    }

    void draw() override {
        Renderer& r = g.r;
        drawCeilingAndFloor();
        r.pushTransform({-camX_, 0});
        drawWall();
        drawFloorThings();

        DepthList dl;
        for (auto& s : strollers_) {
            if (!onScreen(s.x, 60)) continue;
            dl.add(512, [this, &s] {
                Pose p{s.speed > 0 ? Facing::Right : Facing::Left, s.phase, true, g.time + s.x};
                drawCharacter(g.r, s.look, {s.x, 512}, p, 0.72f);
            });
        }
        for (auto& c : crossers_) {
            if (!onScreen(c.x, 60)) continue;
            dl.add(c.y, [this, &c] {
                bool moving = c.wait <= 0;
                Pose p{c.speed > 0 ? Facing::Down : Facing::Up, c.phase, moving, g.time + c.x};
                drawCharacter(g.r, c.look, {c.x, c.y}, p, 0.9f);
            });
        }
        for (auto& m : monitors_) {
            if (!onScreen(m.x, 300)) continue;
            dl.add(548, [this, &m] {
                Pose p{m.speed > 0 ? Facing::Right : Facing::Left, m.phase, true, g.time};
                if (m.sayT > 0) p.mood = Mood::Worried;
                drawCharacter(g.r, monitorLook(), {m.x, 548}, p, 0.95f);
                g.r.roundRect({m.x - 36, 548 - 168, 72, 20}, 6, Pal::Coral);
                g.fonts.bold.draw(g.r, "MONITOR", {m.x, 548 - 169}, 14, Pal::Paper, Align::Center);
            });
        }
        for (auto& o : obstacles_)
            if (onScreen(o.x, 120)) dl.add(kLane + 1, [this, &o] { drawObstacle(o); });
        for (auto& b : balls_)
            if (onScreen(b.x, 40)) dl.add(kLane + 2, [this, &b] {
                g.r.softShadow({b.x, kLane}, 15, 4, 0.3f);
                Vec2 c{b.x, kLane - 15};
                Scenery::ball(g.r, c, 15, Pal::Coral);
                Vec2 d{std::cos(b.spin) * 11, std::sin(b.spin) * 11};  // a stripe that rolls with the ball
                g.r.line(c - d, c + d, 3, Pal::Coral.darker(0.75f));
            });
        for (auto& p : pickups_)
            if (!p.taken && onScreen(p.x, 30)) dl.add(kLane + 3, [this, &p] {
                float b = std::sin(g.time * 4 + p.x) * 4;
                g.r.ellipse({p.x, kLane + 4}, 11, 3.5f, Color(0, 0, 0, 0.12f));
                g.r.radial({p.x, kLane - p.h + b}, 26, 26, Color::hex(0xFFE36E, 0.35f), Color::hex(0xFFE36E, 0));
                g.r.star({p.x, kLane - p.h + b}, 15, 7, Pal::Gold, g.time);
            });
        dl.add(kLane + 4, [this] {
            Pose p{facing_, walkPhase_, moving_ && grounded_, g.time, stun_ > 0 ? 1.f : 0.f};
            p.lift = lift_;
            if (stun_ > 0 || frozen_ > 0) p.mood = Mood::Surprised;
            else if (done_ && !tardy_) p.mood = Mood::Happy;
            drawCharacter(g.r, g.save.look, {px_, kLane}, p, 1.0f);
            if (sprinting_ && moving_ && grounded_)
                for (int i = 0; i < 3; ++i) {
                    float y = kLane - 20 - i * 18.f;
                    float back = -std::copysign(1.f, vx_);
                    g.r.line({px_ + back * 26, y}, {px_ + back * (46 + i * 6), y}, 2.5f, Color(1, 1, 1, 0.7f));
                }
        });
        dl.flush();

        for (auto& m : monitors_)
            if (m.sayT > 0) Ui::bubble(g, {m.x, 548 - 172}, "No running in the halls!", 220);
        for (auto& f : floaters_)
            g.fonts.display.draw(r, "+2s", {f.pos.x, f.pos.y - 40 - f.t * 40}, 24, Pal::Gold.withAlpha(1 - f.t), Align::Center);
        r.popTransform();
        drawHud();
    }

private:
    struct Floater { Vec2 pos; float t; };
    static constexpr float kMonitorSight = 290;

    static const Appearance& monitorLook() {
        static Appearance a = [] {
            Appearance m;
            m.name = "Mr. Grant";
            int v[] = {3, 0, 7, 0, 0, 0, 0, 0, 4, 1, 0, 11, 1, 11, 1};
            for (int i = 0; i < 15; ++i) m.v[i] = v[i];
            m.scale = 1.25f;
            return m;
        }();
        return a;
    }

    bool onScreen(float x, float margin) const { return x > camX_ - margin && x < camX_ + Renderer::W + margin; }

    // Classroom doors along the back wall (but never right where the run ends).
    std::vector<float> doorXs() const {
        std::vector<float> xs;
        for (float x = 760; x < doorX_ - 500; x += 920) xs.push_back(x);
        return xs;
    }

    void build() {
        std::mt19937 rng((unsigned)(g.save.dayNumber * 31 + run_ * 7 + Rng::range(0, 1000)));
        auto rf = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };
        auto ri = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); };
        int d = g.save.difficulty();
        float x = 720;
        int segment = 0;
        while (x < doorX_ - 420) {
            int kind = segment % 5 == 3 ? 4 : ri(0, 3);
            switch (kind) {
                case 0: {  // a kid (or two, later on) crossing the hall
                    int n = 1 + (d >= 3 && ri(0, 1));
                    for (int i = 0; i < n; ++i) {
                        Crosser c;
                        c.look = Catalog::randomize({}, rng);
                        c.x = x + i * 110;
                        c.y = rf(510, 690);
                        c.speed = rf(70, 95 + d * 6) * (ri(0, 1) ? 1 : -1);
                        c.wait = rf(0, 1.2f);
                        crossers_.push_back(c);
                    }
                    break;
                }
                case 1: {  // mop bucket on a wet floor
                    obstacles_.push_back({ObKind::Bucket, x, 52, 46});
                    puddles_.push_back({x - 190, x + 150});
                    break;
                }
                case 2: {  // dropped books or a backpack
                    bool books = ri(0, 1);
                    obstacles_.push_back(books ? Obstacle{ObKind::Books, x, 48, 28} : Obstacle{ObKind::Backpack, x, 44, 36});
                    break;
                }
                case 3: {  // a ball rolling back and forth
                    float range = rf(160, 240);
                    balls_.push_back({x, x - range, x + range, rf(110, 150 + d * 8) * (ri(0, 1) ? 1 : -1)});
                    break;
                }
                case 4: {  // hall monitor
                    Monitor m;
                    m.x = x;
                    m.minX = x - 220;
                    m.maxX = x + 220;
                    m.speed = 55 * (ri(0, 1) ? 1 : -1);
                    monitors_.push_back(m);
                    break;
                }
            }
            // Bonus stars: some on the floor, some up high (jump for those).
            pickups_.push_back({x + rf(170, 230), segment % 2 ? 118.f : 34.f});
            x += rf(400, 480) - d * 10;
            ++segment;
        }
        // Kids strolling along the back of the hall (just for life; they never block you).
        int n = (int)(length_ / 520);
        for (int i = 0; i < n; ++i) {
            Stroller s;
            s.look = Catalog::randomize({}, rng);
            s.x = rf(0, length_);
            s.speed = rf(45, 85) * (ri(0, 1) ? 1 : -1);
            s.phase = rf(0, 6);
            strollers_.push_back(s);
        }
    }

    void finish() {
        done_ = true;
        doneT_ = 0;
    }

    float obstacleOverlap(float x) const {  // returns the obstacle's x, or NaN
        for (auto& o : obstacles_)
            if (std::abs(x - o.x) < o.w / 2 + 14 && lift_ < o.h) return o.x;
        return NAN;
    }

    bool onWet() const {
        if (!grounded_) return false;
        for (auto& p : puddles_)
            if (px_ > p.x0 && px_ < p.x1) return true;
        return false;
    }

    void bump(float fromX) {
        if (stun_ > 0) return;
        stun_ = 0.5f;
        float away = px_ < fromX ? -1.f : 1.f;
        vx_ = away * 300;
        if (grounded_) { vy_ = 260; grounded_ = false; }  // a little hop backwards
        g.audio.play(Sfx::Bump);
    }

    void updatePlayer(float dt) {
        float move = g.input.moveVector().x;
        if (std::abs(move) > 0.01f) move = move > 0 ? 1.f : -1.f;
        sprinting_ = g.input.down(Action::Sprint);
        bool jump = g.input.pressed(Action::Up) || g.input.pressed(Action::Interact);
        if (stun_ > 0) { stun_ -= dt; move = 0; jump = false; }
        if (frozen_ > 0) { frozen_ -= dt; move = 0; jump = false; }

        float speed = sprinting_ ? kSprint : kWalk;
        bool wet = onWet();
        float accel = wet ? 1.4f : grounded_ ? 12.f : 5.f;
        vx_ += (move * speed - vx_) * std::min(1.f, accel * dt);
        if (wet && std::abs(move) > 0 && !wasWet_) g.audio.play(Sfx::Slide);
        wasWet_ = wet;

        if (jump && grounded_) {
            vy_ = kJump;
            grounded_ = false;
            g.audio.play(Sfx::Click);
        }
        if (!grounded_) {
            vy_ -= kGravity * dt;
            lift_ += vy_ * dt;
            if (lift_ <= 0) {
                lift_ = 0;
                vy_ = 0;
                grounded_ = true;
            }
        }

        float next = clampf(px_ + vx_ * dt, 120, length_ - 120);
        float hit = obstacleOverlap(next);
        if (!std::isnan(hit)) {
            if (std::isnan(obstacleOverlap(px_))) {
                bump(hit);
                next = px_;
            }
        }
        px_ = next;

        moving_ = std::abs(vx_) > 25;
        if (moving_ && grounded_) walkPhase_ += dt * (sprinting_ ? 16 : 11);
        if (std::abs(move) > 0) facing_ = move < 0 ? Facing::Left : Facing::Right;
    }

    void updateBackground(float dt) {
        for (auto& s : strollers_) {
            s.x += s.speed * dt;
            s.phase += dt * 9;
            if (s.x < -80) s.x += length_ + 160;
            if (s.x > length_ + 80) s.x -= length_ + 160;
        }
        for (auto& b : balls_) b.spin += b.speed * dt / 15;
    }

    void updateHazards(float dt) {
        for (auto& c : crossers_) {
            if (c.wait > 0) {
                c.wait -= dt;
            } else {
                c.y += c.speed * dt;
                c.phase += dt * 10;
                if (c.y > 700 || c.y < 506) {
                    c.y = clampf(c.y, 506, 700);
                    c.speed = -c.speed;
                    c.wait = 0.8f + std::fmod(c.x, 7.f) * 0.15f;
                }
            }
            if (std::abs(c.y - kLane) < 20 && std::abs(c.x - px_) < 28 && lift_ < 70) bump(c.x);
        }
        for (auto& b : balls_) {
            b.x += b.speed * dt;
            if (b.x < b.minX || b.x > b.maxX) {
                b.x = clampf(b.x, b.minX, b.maxX);
                b.speed = -b.speed;
            }
            if (std::abs(b.x - px_) < 28 && lift_ < 28) bump(b.x);
        }
        for (auto& m : monitors_) {
            m.x += m.speed * dt;
            m.phase += dt * 8;
            if (m.x < m.minX || m.x > m.maxX) {
                m.x = clampf(m.x, m.minX, m.maxX);
                m.speed = -m.speed;
            }
            m.cooldown -= dt;
            m.sayT -= dt;
            bool running = sprinting_ && moving_ && std::abs(vx_) > kWalk + 20;
            if (m.cooldown <= 0 && running && std::abs(m.x - px_) < kMonitorSight) {
                g.audio.play(Sfx::Whistle);
                m.sayT = 2.0f;
                m.cooldown = 2.5f;
                px_ = std::max(140.f, px_ - 420);
                lift_ = 0;
                vy_ = 0;
                grounded_ = true;
                for (int guard = 0; guard < 40 && !std::isnan(obstacleOverlap(px_)) && px_ > 140; ++guard) px_ -= 30;
                vx_ = 0;
                frozen_ = 0.9f;
                g.toast("Sent back! Walk near the Hall Monitor.", Pal::Coral);
            }
        }
    }

    // ---- Drawing ---------------------------------------------------------

    // Floor tiles in gentle perspective: seams fan out from the middle of the
    // screen, so the floor looks like it stretches toward the back wall.
    float persp(float sx, float y) const { return 640 + (sx - 640) * (1 + (y - kFloorTop) / kFloorTop * 0.9f); }

    void drawCeilingAndFloor() {
        Renderer& r = g.r;
        // Floor
        static const float rows[] = {kFloorTop, 510, 556, 610, 672, 742};
        Color ca = Color::hex(0xEDE6D8), cb = Color::hex(0xD5CAB6);
        const float tw = 96;
        int i0 = (int)std::floor((camX_ - 900) / tw), i1 = (int)std::ceil((camX_ + Renderer::W + 900) / tw);
        for (int row = 0; row < 5; ++row) {
            float y0 = rows[row], y1 = rows[row + 1];
            for (int i = i0; i < i1; ++i) {
                float sx0 = i * tw - camX_, sx1 = (i + 1) * tw - camX_;
                Vec2 a{persp(sx0, y0), y0}, b{persp(sx1, y0), y0}, c{persp(sx1, y1), y1}, d{persp(sx0, y1), y1};
                if (std::max(b.x, c.x) < -10 || std::min(a.x, d.x) > Renderer::W + 10) continue;
                Color col = ((i + row) & 1) ? cb : ca;
                if (Scenery::hash01(i * 31 + row, 5) < 0.25f) col = col.darker(0.97f);
                r.quad(a, b, c, d, col);
                r.quad(a, {a.x + 2, a.y}, {d.x + 2, d.y}, d, ca.darker(0.86f));  // seam
            }
            r.rect({0, y0, Renderer::W, 1.5f}, ca.darker(0.86f));
            r.rect({0, y0 + 1.5f, Renderer::W, 1.5f}, Color(1, 1, 1, 0.3f));
        }
        r.pattern(Pattern::Speckle, {0, kFloorTop, Renderer::W, Renderer::H - kFloorTop}, {180, 180}, Color(0.3f, 0.25f, 0.3f, 0.3f),
                  {-camX_, 0});
        // Polished reflection band and a soft shadow along the wall
        r.rectGradient({0, kFloorTop, Renderer::W, 60}, Color(0.12f, 0.06f, 0.16f, 0.16f), Color(0.12f, 0.06f, 0.16f, 0));
        r.rectGradient({0, 560, Renderer::W, 50}, Color(1, 1, 1, 0), Color(1, 1, 1, 0.12f));
        r.rectGradient({0, 610, Renderer::W, 50}, Color(1, 1, 1, 0.12f), Color(1, 1, 1, 0));
        // Ceiling
        r.rectGradient({0, 0, Renderer::W, kCeiling}, Color::hex(0xD8D0C4), Color::hex(0xEAE3D8));
        r.rect({0, kCeiling - 6, Renderer::W, 6}, Color::hex(0xC9BBA6));
    }

    void drawWall() {
        Renderer& r = g.r;
        float x0 = camX_ - 40, x1 = camX_ + Renderer::W + 40;
        Rect wall{x0, kCeiling, x1 - x0, kFloorTop - kCeiling};
        static const Color stripe[] = {Color::hex(0x5B8DEF), Color::hex(0xF26D6D), Color::hex(0x4FBF9F)};
        Color lc = stripe[run_ % 3];
        r.rect(wall, Color::hex(0xF4DDB6));
        r.pattern(Pattern::Noise, wall, {300, 300}, Color(0.5f, 0.3f, 0.1f, 0.09f));
        r.rectGradient({x0, kCeiling, wall.w, 30}, Color(0.12f, 0.06f, 0.16f, 0.12f), Color(0.12f, 0.06f, 0.16f, 0));
        // School-colour stripe just above the lockers
        r.rect({x0, kLockerTop - 26, wall.w, 12}, lc);
        r.rect({x0, kLockerTop - 26, wall.w, 3}, lc.lighter(0.3f));

        auto doors = doorXs();
        auto nearDoor = [&](float x, float pad) {
            for (float d : doors)
                if (std::abs(x - d) < 70 + pad) return true;
            return std::abs(x - doorX_) < 105 + pad;
        };

        // Ceiling lamps
        for (int i = (int)(x0 / 420) - 1; i * 420.f < x1 + 420; ++i) {
            float lx = i * 420.f + 210;
            r.radial({lx, kCeiling + 10}, 230, 90, Color::hex(0xFFF6DA, 0.35f), Color::hex(0xFFF6DA, 0));
            r.roundRect({lx - 70, kCeiling - 14, 140, 12}, 4, Color::hex(0xFFFDF2));
            r.rect({lx - 66, kCeiling - 4, 132, 3}, Color::hex(0xD9CFBC));
        }

        // Decorations above the lockers, every 300px, skipping the doors
        for (int i = (int)(x0 / 300) - 1; i * 300.f < x1 + 300; ++i) {
            float cx = i * 300.f + 150;
            if (nearDoor(cx, 90)) continue;
            switch (((i % 4) + 4) % 4) {
                case 0: Scenery::corkBoard(r, {cx - 85, 120, 170, 110}); break;
                case 1: drawPoster(cx, i); break;
                case 2: drawClock({cx, 160}); break;
                default: drawTrophyCase({cx - 75, 110, 150, 120}); break;
            }
        }

        // Lockers
        const float lw = 50;
        for (int i = (int)(x0 / lw) - 1; i * lw < x1; ++i) {
            float lx = i * lw;
            if (nearDoor(lx + lw / 2, 0)) continue;
            Scenery::locker(r, {lx + 1, kLockerTop, lw - 2, kFloorTop - kLockerTop - 12}, i % 7 == 3 ? lc.lighter(0.12f) : lc);
        }
        // Baseboard
        r.rect({x0, kFloorTop - 12, wall.w, 12}, Color::hex(0x8C5A3C));
        r.rect({x0, kFloorTop - 12, wall.w, 3}, Color::hex(0xA9734F));

        for (int i = 0; i < (int)doors.size(); ++i)
            if (doors[i] > x0 - 120 && doors[i] < x1 + 120) drawClassDoor(doors[i], false, 101 + run_ * 10 + i);
        drawClassDoor(doorX_, true, 0);
    }

    void drawPoster(float cx, int i) {
        Renderer& r = g.r;
        static const uint32_t bg[] = {0xFFF4B8, 0xD6F0FF, 0xFFD9E8, 0xDDF5D4};
        Rect p{cx - 60, 112, 120, 140};
        r.rect({p.x + 4, p.y + 6, p.w, p.h}, Color(0.12f, 0.06f, 0.16f, 0.15f));
        r.rect(p, Color::hex(bg[((i / 4) % 4 + 4) % 4]));
        r.circle({cx, p.y + 2}, 4, Color::hex(0xE5484D));
        // A child's crayon drawing: sun, house, and a stick-figure friend
        r.circle({p.x + 26, p.y + 30}, 13, Color::hex(0xFFC93C));
        for (int k = 0; k < 8; ++k) {
            float a = k * PI / 4;
            r.line({p.x + 26 + std::cos(a) * 16, p.y + 30 + std::sin(a) * 16}, {p.x + 26 + std::cos(a) * 22, p.y + 30 + std::sin(a) * 22}, 2.5f,
                   Color::hex(0xFFB020));
        }
        r.rect({p.x + 58, p.y + 74, 46, 40}, Color::hex(0xF26D6D));
        r.triangle({p.x + 52, p.y + 76}, {p.x + 110, p.y + 76}, {p.x + 81, p.y + 48}, Color::hex(0x6E58A8));
        r.rect({p.x + 76, p.y + 94, 12, 20}, Color::hex(0x7A4C33));
        Vec2 f{p.x + 30, p.y + 86};
        r.circle(f, 8, Color::hex(0x3B2F4A));
        r.circle(f, 6, Color::hex(0xFFE0C0));
        r.line({f.x, f.y + 8}, {f.x, f.y + 26}, 2.5f, Color::hex(0x3B2F4A));
        r.line({f.x - 10, f.y + 14}, {f.x + 10, f.y + 14}, 2.5f, Color::hex(0x3B2F4A));
        r.line({f.x, f.y + 26}, {f.x - 7, f.y + 38}, 2.5f, Color::hex(0x3B2F4A));
        r.line({f.x, f.y + 26}, {f.x + 7, f.y + 38}, 2.5f, Color::hex(0x3B2F4A));
        r.rect({p.x, p.y + p.h - 18, p.w, 18}, Color::hex(0x8FD07A));
    }

    void drawClock(Vec2 c) {
        Renderer& r = g.r;
        r.circle({c.x + 3, c.y + 5}, 36, Color(0.12f, 0.06f, 0.16f, 0.15f));
        r.circle(c, 36, Color::hex(0x3B2F4A));
        r.circle(c, 31, Color::hex(0xFFFDF5));
        for (int i = 0; i < 12; ++i) {
            float a = i * PI / 6;
            r.circle(c + Vec2{std::cos(a), std::sin(a)} * 25, i % 3 ? 1.5f : 2.5f, Color::hex(0x6B5E7B));
        }
        // The hands race along with the time left.
        float frac = timeLeft_ / limit_;
        float mA = -PI / 2 + (1 - frac) * 2 * PI, hA = -PI / 2 + 0.6f + (1 - frac) * 0.5f;
        r.line(c, c + Vec2{std::cos(hA), std::sin(hA)} * 15, 3.5f, Color::hex(0x3B2F4A));
        r.line(c, c + Vec2{std::cos(mA), std::sin(mA)} * 23, 2.5f, Color::hex(0xE5484D));
        r.circle(c, 3, Color::hex(0x3B2F4A));
    }

    void drawTrophyCase(const Rect& tc) {
        Renderer& r = g.r;
        r.rect({tc.x + 4, tc.y + 6, tc.w, tc.h}, Color(0.12f, 0.06f, 0.16f, 0.15f));
        r.rect(tc, Color::hex(0x9A6A45));
        r.rectGradient({tc.x + 7, tc.y + 7, tc.w - 14, tc.h - 14}, Color::hex(0xCFEAF7), Color::hex(0xA6CDE2));
        r.rect({tc.x + 7, tc.y + tc.h * 0.55f, tc.w - 14, 4}, Color::hex(0x9A6A45));
        for (int shelf = 0; shelf < 2; ++shelf) {
            float by = shelf == 0 ? tc.y + tc.h * 0.55f : tc.y + tc.h - 7;
            for (int k = 0; k < 3; ++k) {
                Vec2 b{tc.x + 34 + k * 41.f, by};
                Color cup = (k + shelf) % 3 == 1 ? Color::hex(0xC9D3DD) : Color::hex(0xFFC93C);
                r.rect({b.x - 7, b.y - 5, 14, 5}, Color::hex(0x6B4A2E));
                r.quad({b.x - 9, b.y - 26}, {b.x + 9, b.y - 26}, {b.x + 3, b.y - 7}, {b.x - 3, b.y - 7}, cup);
                r.circle({b.x - 3, b.y - 21}, 2.2f, Color(1, 1, 1, 0.6f));
            }
        }
        r.quad({tc.x + 22, tc.y + 7}, {tc.x + 38, tc.y + 7}, {tc.x + 18, tc.y + tc.h - 7}, {tc.x + 2, tc.y + tc.h - 7}, Color(1, 1, 1, 0.2f));
    }

    void drawClassDoor(float cx, bool destination, int number) {
        Renderer& r = g.r;
        float w = destination ? 170 : 110, top = destination ? 236 : 262;
        Rect frame{cx - w / 2 - 12, top - 12, w + 24, kFloorTop - top + 12};
        r.rect({frame.x + 5, frame.y + 6, frame.w, frame.h - 6}, Color(0.12f, 0.06f, 0.16f, 0.15f));
        r.rect(frame, Color::hex(0xFFF3E0));
        r.rect({frame.x, frame.y, 4, frame.h}, Color::hex(0xD9CBB5));
        Rect door{cx - w / 2, top, w, kFloorTop - top};
        if (destination) {
            r.rectGradient(door, Color::hex(0x6E96D6), Color::hex(0x4C73B5));
            r.rect({cx - 2, top, 4, door.h}, Color::hex(0x3F5F96));
            for (float s = -1; s <= 1; s += 2) {
                r.rect({cx + s * 42 - 16, top + 26, 32, 56}, Color::hex(0xBFE3F5));
                r.rect({cx + s * 42 - 16, top + 26, 9, 56}, Color(1, 1, 1, 0.35f));
                r.roundRect({cx + s * 13 - 3, top + 118, 6, 22}, 3, Pal::Gold);
            }
            // Sign above, and a welcoming glow
            r.roundRect({cx - 82, top - 62, 164, 44}, 8, Color::hex(0xD9CBB5));
            r.roundRect({cx - 80, top - 64, 160, 42}, 8, Pal::Paper);
            const auto& sched = daySchedule();
            const ScheduleStep& nx = sched[g.day.step + 1];
            std::string label = nx.kind == PeriodKind::Class ? subjectName((Subject)nx.index) : "Lunch";
            g.fonts.display.draw(r, label, {cx, top - 62}, 28, Pal::Ink, Align::Center);
            float glow = 0.35f + 0.2f * std::sin(g.time * 4);
            r.radial({cx, kFloorTop + 40}, 170, 50, Color::hex(0xFFE36E, glow), Color::hex(0xFFE36E, 0));
            // Bouncing arrow
            float by = top - 96 + std::sin(g.time * 5) * 6;
            r.triangle({cx - 16, by}, {cx + 16, by}, {cx, by + 20}, Pal::Coral);
            r.rect({cx - 6, by - 18, 12, 18}, Pal::Coral);
        } else {
            r.rectGradient(door, Color::hex(0x9A6544), Color::hex(0x7A4C33));
            r.pattern(Pattern::Grain, door, {90, 300}, Color(0.3f, 0.15f, 0.05f, 0.25f), {cx, 0});
            r.rect({cx - 22, top + 22, 44, 62}, Color::hex(0xBFE3F5));
            r.rect({cx - 22, top + 22, 12, 62}, Color(1, 1, 1, 0.35f));
            r.circle({cx + 36, top + 112}, 5, Pal::Gold);
            r.roundRect({cx - 22, top - 40, 44, 24}, 5, Color::hex(0x3B2F4A));
            g.fonts.bold.draw(r, std::to_string(number), {cx, top - 39}, 16, Pal::Paper, Align::Center);
        }
    }

    void drawFloorThings() {
        Renderer& r = g.r;
        // Puddles of a freshly mopped floor
        for (auto& p : puddles_) {
            if (!onScreen((p.x0 + p.x1) / 2, (p.x1 - p.x0))) continue;
            float cx = (p.x0 + p.x1) / 2, rx = (p.x1 - p.x0) / 2;
            r.ellipse({cx, kLane + 4}, rx + 4, 40, Color::hex(0x7FB8D8, 0.3f));
            r.ellipse({cx, kLane + 4}, rx, 36, Color::hex(0xA6DCF5, 0.5f));
            r.ellipse({cx - rx * 0.3f, kLane - 8}, rx * 0.35f, 6, Color(1, 1, 1, 0.5f));
            r.ellipse({cx + rx * 0.4f, kLane + 16}, rx * 0.15f, 4, Color(1, 1, 1, 0.4f));
        }
        // The Hall Monitor's watch zone
        for (auto& m : monitors_) {
            if (!onScreen(m.x, kMonitorSight)) continue;
            float pulse = 0.2f + 0.06f * std::sin(g.time * 4);
            r.radial({m.x, kLane}, kMonitorSight, 70, Color(1, 0.35f, 0.35f, pulse), Color(1, 0.35f, 0.35f, 0));
        }
    }

    void drawObstacle(const Obstacle& o) {
        Renderer& r = g.r;
        Vec2 p{o.x, kLane};
        switch (o.kind) {
            case ObKind::Bucket: {
                r.softShadow({p.x - 10, p.y + 2}, 50, 10, 0.3f);
                r.beginOutline({p.x - 85, p.y - 125, 130, 135});
                r.line({p.x + 8, p.y - 42}, {p.x + 30, p.y - 115}, 5, Color::hex(0xB98455));
                r.line({p.x + 9, p.y - 42}, {p.x + 31, p.y - 115}, 1.5f, Color(1, 1, 1, 0.3f));
                Color yel = Color::hex(0xF7C948);
                r.quad({p.x - 26, p.y - 40}, {p.x + 26, p.y - 40}, {p.x + 21, p.y}, {p.x - 21, p.y}, yel);
                r.quad({p.x + 8, p.y - 40}, {p.x + 26, p.y - 40}, {p.x + 21, p.y}, {p.x + 8, p.y}, yel.darker(0.85f));
                r.rect({p.x - 24, p.y - 28, 48, 4}, yel.darker(0.8f));
                r.ellipse({p.x, p.y - 40}, 26, 8, Color::hex(0xE0B23A));
                r.ellipse({p.x, p.y - 40}, 22, 6, Color::hex(0x7FC4E8));
                r.ellipse({p.x - 6, p.y - 41}, 8, 2, Color(1, 1, 1, 0.6f));
                for (int s = -1; s <= 1; s += 2) r.circle({p.x + s * 16, p.y + 1}, 4, Color::hex(0x3B2F4A));
                Vec2 sgn{p.x - 56, p.y - 4};
                r.quad({sgn.x - 16, sgn.y}, {sgn.x + 16, sgn.y}, {sgn.x + 10, sgn.y - 58}, {sgn.x - 10, sgn.y - 58}, Color::hex(0xFFD93D));
                r.rect({sgn.x - 13, sgn.y - 52, 26, 5}, Color::hex(0x3B2F4A));
                r.triangle({sgn.x - 9, sgn.y - 12}, {sgn.x + 9, sgn.y - 12}, {sgn.x, sgn.y - 38}, Color::hex(0x3B2F4A));
                r.triangle({sgn.x - 6, sgn.y - 14}, {sgn.x + 6, sgn.y - 14}, {sgn.x, sgn.y - 33}, Color::hex(0xFFD93D));
                r.rect({sgn.x - 1, sgn.y - 29, 2, 9}, Color::hex(0x3B2F4A));
                r.endOutline(Scenery::kOutline, 2.f);
                break;
            }
            case ObKind::Books: {
                r.softShadow({p.x, p.y + 1}, 32, 6, 0.3f);
                r.beginOutline({p.x - 45, p.y - 45, 90, 50});
                static const uint32_t cs[] = {0x5B8DEF, 0xF26D6D, 0x4FBF9F};
                for (int k = 0; k < 3; ++k) {
                    float y = p.y - 9 - k * 9.f, off = (k == 1 ? 5.f : k == 2 ? -3.f : 0.f);
                    Color c = Color::hex(cs[k]);
                    r.roundRect({p.x - 24 + off, y, 48, 9}, 2, c);
                    r.rect({p.x - 21 + off, y + 2, 42, 4}, Color::hex(0xFFFDF7));
                    r.rect({p.x - 24 + off, y, 5, 9}, c.darker(0.8f));
                }
                r.endOutline(Scenery::kOutline, 1.8f);
                break;
            }
            case ObKind::Backpack: {
                r.softShadow({p.x, p.y + 1}, 28, 6, 0.3f);
                r.beginOutline({p.x - 40, p.y - 55, 80, 60});
                Color bp = Color::hex(0x9B7BE0);
                r.roundRect({p.x - 20, p.y - 36, 40, 36}, 10, bp);
                r.roundRect({p.x - 14, p.y - 16, 28, 14}, 4, bp.darker(0.85f));
                r.arc({p.x, p.y - 36}, 10, 4, PI, 2 * PI, bp.darker(0.75f));
                r.rect({p.x - 2, p.y - 14, 4, 6}, Pal::Gold);
                r.roundRect({p.x - 16, p.y - 33, 10, 4}, 2, Color(1, 1, 1, 0.3f));
                r.endOutline(Scenery::kOutline, 1.8f);
                break;
            }
        }
    }

    void drawHud() {
        Renderer& r = g.r;
        // Timer
        Rect tb{440, 14, 400, 54};
        r.roundRect({tb.x, tb.y + 3, tb.w, tb.h}, 16, Pal::Shadow);
        r.roundRect(tb, 16, Pal::Paper);
        int secs = (int)std::ceil(timeLeft_);
        Color tc = timeLeft_ / limit_ > 0.3f ? Pal::Teal : timeLeft_ / limit_ > 0.12f ? Pal::Gold : Pal::Red;
        g.fonts.display.draw(r, std::to_string(secs / 60) + ":" + (secs % 60 < 10 ? "0" : "") + std::to_string(secs % 60),
                             {tb.x + 64, tb.y + 8}, 34, tc, Align::Center);
        Ui::meter(g, {tb.x + 120, tb.y + 18, 260, 18}, timeLeft_ / limit_, tc);
        // Progress, left to right toward the door
        float prog = clampf((px_ - kStartX) / (doorX_ - 30 - kStartX), 0, 1);
        Rect pb{340, 690, 600, 14};
        r.roundRect({pb.x - 4, pb.y - 4, pb.w + 8, pb.h + 8}, 11, Color(0.12f, 0.06f, 0.16f, 0.35f));
        r.roundRect(pb, 7, Color(1, 1, 1, 0.5f));
        r.roundRect({pb.x, pb.y, std::max(14.f, pb.w * prog), pb.h}, 7, Pal::Coral.withAlpha(0.8f));
        r.circle({pb.x + pb.w * prog, pb.y + 7}, 12, Pal::Coral);
        r.circle({pb.x + pb.w * prog, pb.y + 7}, 5, Pal::Paper);
        r.star({pb.x + pb.w + 18, pb.y + 7}, 15, 6.5f, Pal::Gold);
        // Controls hint
        if (t_ < 6) {
            float a = std::min(1.f, (6 - t_));
            Rect hb{230, 80, 820, 50};
            r.roundRect(hb, 16, Pal::Ink.withAlpha(0.85f * a));
            g.fonts.bold.draw(r, "A / D to walk  -  Space or W to jump  -  Shift to sprint (not near the Monitor!)", {640, hb.y + 12}, 20,
                              Pal::Paper.withAlpha(a), Align::Center);
        }
        if (done_) {
            r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.3f));
            Rect p{390, 220, 500, 260};
            Ui::panel(g, p);
            if (tardy_) {
                Ui::title(g, "Tardy!", {640, p.y + 26}, 60, Pal::Coral);
                g.fonts.body.drawWrapped(r, nextIsClass_ ? "The bell rang before you got there. You'll lose a star in this class."
                                                         : "The bell rang before you got there!",
                                         {p.x + 40, p.y + 110}, 22, p.w - 80, Pal::Ink, Align::Center);
            } else {
                Ui::title(g, "Made it!", {640, p.y + 22}, 60, Pal::Teal);
                Ui::stars(g, {640, p.y + 150}, stars_, 3, 30);
                g.fonts.bold.draw(r, std::to_string(collected_) + " bonus stars grabbed", {640, p.y + 200}, 20, Pal::InkSoft, Align::Center);
            }
        }
    }

    int run_;
    float length_, limit_, timeLeft_, doorX_;
    float t_ = 0, camX_ = 0;
    float px_, vx_ = 0, lift_ = 0, vy_ = 0;
    bool grounded_ = true;
    Facing facing_ = Facing::Right;
    float walkPhase_ = 0;
    bool moving_ = false, sprinting_ = false, wasWet_ = false;
    float stun_ = 0, frozen_ = 0;
    bool done_ = false, left_ = false, tardy_ = false, nextIsClass_ = true;
    float doneT_ = 0;
    int stars_ = 0, collected_ = 0;
    std::vector<Obstacle> obstacles_;
    std::vector<Puddle> puddles_;
    std::vector<Ball> balls_;
    std::vector<Crosser> crossers_;
    std::vector<Stroller> strollers_;
    std::vector<Monitor> monitors_;
    std::vector<Pickup> pickups_;
    std::vector<Floater> floaters_;
};
}  // namespace

std::unique_ptr<Scene> makeHallwayScene(Game& g, int run) { return std::make_unique<HallwayScene>(g, run); }
