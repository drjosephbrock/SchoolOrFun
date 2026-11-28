#include "game/CharacterArt.h"
#include "game/Scenery.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
enum class DKind { Airplane, Psst, Bird, Note, Phone, ClickMe, Doodle };

struct Distraction {
    DKind kind;
    Vec2 pos;
    Vec2 vel;
    float age = 0, life = 6;
    bool bait = false;
    int who = -1;        // classmate involved, if any
    float dying = -1;    // >=0 while popping away
    float blockAt = -1;  // a friend will block it at this age
    int blocker = -1;
};

struct Floater { std::string text; Vec2 pos; Color color; float t = 0; };

const Vec2 kDeskPos[kClassmateCount] = {{200, 380}, {480, 380}, {800, 380}, {1080, 380}, {330, 500}, {950, 500}};
const Vec2 kPlayerDesk{640, 520};

class ClassScene : public Scene {
public:
    ClassScene(Game& g, Subject s) : Scene(g), subject_(s) {
        tardy_ = g.day.pendingTardy;
        g.day.pendingTardy = false;
        questions_ = g.questions.buildClass(s, kQuestionsPerClass, g.save.seen[(int)s], g.save.difficulty(), g.rng);
        if (s == Subject::Reading) {
            if (g.day.tray == TrayEffect::Balanced) drainMult_ = 0.7f;
            if (g.day.tray == TrayEffect::SugarCrash) drainMult_ = 1.3f;
        }
        hintFriend_ = s == Subject::Music ? (int)Leo : s == Subject::Reading ? (int)Theo : -1;
        hintAvailable_ = hintFriend_ >= 0 && heartsFor(g.save.friendship[hintFriend_]) >= 3;
        int d = g.save.difficulty();
        spawnEvery_ = std::max(2.4f, 5.6f - 0.4f * d);
        questionTime_ = std::max(20.f, 30.f - d);  // young readers need time
        startQuestion();
    }

    void update(float dt) override {
        animT_ += dt;
        for (auto& f : floaters_) f.t += dt;
        std::erase_if(floaters_, [](const Floater& f) { return f.t > 1.4f; });
        if (teacherSayT_ > 0) teacherSayT_ -= dt;

        if (phase_ == Phase::Asking) updateAsking(dt);
        for (auto& d : distractions_)
            if (d.dying >= 0) d.dying += dt;
        std::erase_if(distractions_, [](const Distraction& d) { return d.dying > 0.3f; });
    }

    void draw() override {
        drawRoom();
        drawBoard();
        drawHud();
        for (auto& d : distractions_) drawDistraction(d);
        for (auto& f : floaters_) {
            float a = 1 - f.t / 1.4f;
            g.fonts.display.draw(g.r, f.text, {f.pos.x, f.pos.y - f.t * 40}, 26, f.color.withAlpha(a), Align::Center);
        }
        drawVignette();
        if (phase_ == Phase::Asking) drawAnswers();
        if (phase_ == Phase::Feedback) drawFeedback();
        if (phase_ == Phase::Done) drawSummary();
    }

private:
    enum class Phase { Asking, Feedback, Done } phase_ = Phase::Asking;
    const Question& q() const { return questions_[index_]; }

    void startQuestion() {
        timeLeft_ = questionTime_;
        removed_ = -1;
        spawnT_ = 1.5f;
        phase_ = Phase::Asking;
        if (!q().sound.empty()) playSound();
    }

    void playSound() {
        for (auto& n : q().sound) g.audio.note(n);
    }

    void updateAsking(float dt) {
        // Focus: active distractions drain it; calm moments restore it.
        int active = 0;
        for (auto& d : distractions_)
            if (!d.bait && d.dying < 0) ++active;
        if (active > 0) focus_ -= 5.f * active * drainMult_ * dt;
        else focus_ += 4.f * dt;
        focus_ = clampf(focus_, 0, 100);

        float speed = 1.f + std::max(0.f, (50 - focus_) / 50) * 0.7f;
        timeLeft_ -= dt * speed;
        if (timeLeft_ <= 0) {
            answer(-1);
            return;
        }

        spawnT_ -= dt;
        if (spawnT_ <= 0 && distractions_.size() < 3) {
            spawn();
            spawnT_ = spawnEvery_ * Rng::rangef(0.75f, 1.25f);
        }

        for (auto& d : distractions_) {
            if (d.dying >= 0) continue;
            d.age += dt;
            d.pos += d.vel * dt;
            if (d.blockAt >= 0 && d.age >= d.blockAt) {
                d.dying = 0;
                floaters_.push_back({Cast::classmate(d.blocker).name + " helped!", d.pos, Pal::Pink});
                g.audio.play(Sfx::Pop);
                continue;
            }
            if (d.age >= d.life) {
                d.dying = 0;
                if (d.bait) {
                    focus_ = std::min(100.f, focus_ + 5);
                    floaters_.push_back({"Ignored it! +Focus", d.pos, Pal::Teal});
                    g.audio.play(Sfx::Pickup);
                }
            }
        }

        // Clicking distractions
        if (g.input.mousePressed()) {
            Vec2 m = g.input.mouse();
            for (auto it = distractions_.rbegin(); it != distractions_.rend(); ++it) {
                Distraction& d = *it;
                if (d.dying >= 0 || dist(m, d.pos) > 44) continue;
                d.dying = 0;
                g.input.consumeClick();
                if (d.bait) {
                    focus_ = std::max(0.f, focus_ - 15);
                    floaters_.push_back({"Oops! That was Bait!", d.pos, Pal::Red});
                    g.audio.play(Sfx::Wrong);
                } else {
                    focus_ = std::min(100.f, focus_ + 2);
                    floaters_.push_back({"Shoo!", d.pos, Pal::Teal});
                    g.audio.play(Sfx::Pop);
                }
                break;
            }
        }
    }

    void spawn() {
        Distraction d;
        bool bait = Rng::chance(0.3f);
        int jaydenHearts = heartsFor(g.save.friendship[Jayden]);
        if (bait) {
            d.bait = true;
            d.kind = Rng::chance(0.5f) ? DKind::ClickMe : DKind::Doodle;
            d.life = 4.5f;
            if (d.kind == DKind::Doodle) {
                d.who = Priya;
                d.pos = kDeskPos[Priya] + Vec2{0, -120};
            } else {
                d.pos = {Rng::rangef(260, 1020), Rng::rangef(300, 470)};
            }
        } else {
            int k = Rng::range(0, 4);
            d.kind = (DKind)k;
            switch (d.kind) {
                case DKind::Airplane:
                    d.pos = {-40, Rng::rangef(280, 340)};
                    d.vel = {Rng::rangef(110, 150), Rng::rangef(-8, 8)};
                    d.life = 12;
                    break;
                case DKind::Psst: {
                    std::vector<int> who;
                    for (int i = 0; i < kClassmateCount; ++i)
                        if (!(i == Jayden && jaydenHearts >= 3)) who.push_back(i);
                    if (jaydenHearts < 3) who.push_back(Jayden);  // Jayden loves a good "psst!"
                    d.who = Rng::pick(who);
                    d.pos = kDeskPos[d.who] + Vec2{0, -125};
                    d.life = 7;
                    break;
                }
                case DKind::Bird: d.pos = {1150, 200}; d.life = 8; break;
                case DKind::Note: d.pos = {Rng::rangef(460, 820), 470}; d.life = 8; break;
                default: d.pos = {kPlayerDesk.x + 90, kPlayerDesk.y - 40}; d.life = 7; break;
            }
            if (d.kind == DKind::Phone) g.audio.play(Sfx::Buzz);
            if (d.kind == DKind::Psst || d.kind == DKind::Bird) g.audio.play(Sfx::Giggle);
            // Close friends sometimes handle a distraction for you.
            std::vector<int> helpers;
            for (int i = 0; i < kClassmateCount; ++i)
                if (heartsFor(g.save.friendship[i]) >= 3 && i != d.who) helpers.push_back(i);
            if (!helpers.empty() && Rng::chance(0.15f + 0.05f * helpers.size())) {
                d.blocker = Rng::pick(helpers);
                d.blockAt = Rng::rangef(1.0f, 2.0f);
            }
        }
        distractions_.push_back(d);
    }

    void answer(int choice) {
        bool right = choice == q().correct;
        lastChoice_ = choice;
        lastRight_ = right;
        if (right) {
            ++correct_;
            g.audio.play(Sfx::Correct);
            static const char* praise[] = {"Great job!", "Correct!", "Nice thinking!", "You got it!", "Brilliant!"};
            teacherSay_ = praise[Rng::range(0, 4)];
        } else {
            g.audio.play(Sfx::Wrong);
            teacherSay_ = choice < 0 ? "Time's up!" : "Not quite!";
        }
        teacherSayT_ = 2.0f;
        for (auto& d : distractions_) if (d.dying < 0) d.dying = 0;
        phase_ = Phase::Feedback;
    }

    void next() {
        ++index_;
        if (index_ >= (int)questions_.size()) {
            phase_ = Phase::Done;
            stars_ = classStars(correct_, tardy_);
            if (stars_ > 0) g.audio.play(Sfx::Star);
            return;
        }
        startQuestion();
    }

    // --- Drawing ----------------------------------------------------------

    void drawRoom() {
        Renderer& r = g.r;
        if (g.drawSprite("classroom", {0, 0, Renderer::W, Renderer::H})) {
            // custom background art
        } else {
            static const uint32_t wall[] = {0xF3DDC4, 0xDCE8F5, 0xE0EED8, 0xF3DFEA};
            Scenery::classroom(r, g.time, Color::hex(wall[(int)subject_]));
            drawWallDecor();
        }
        // Teacher
        Pose tp{Facing::Down, 0, false, g.time};
        if (phase_ == Phase::Feedback) tp.mood = lastRight_ ? Mood::Happy : Mood::Worried;
        drawCharacter(r, Cast::teacher(subject_).look, {125, 300}, tp, 1.0f);
        if (teacherSayT_ > 0) Ui::bubble(g, {150, 165}, teacherSay_, 200);

        // Desks and classmates, seated on chairs and facing the board (seen from behind).
        static const uint32_t chairColors[] = {0x5B8DEF, 0xF26D6D, 0x4FBF9F, 0xFFB547, 0x9B7BE0, 0xF486B8};
        DepthList dl;
        for (int i = 0; i < kClassmateCount; ++i) {
            Vec2 p = kDeskPos[i];
            dl.add(p.y, [this, p, i] {
                Scenery::desk(g.r, {p.x, p.y - 54}, 1.0f, i);
                Pose sp{Facing::Up, 0, false, g.time + i, 0, true, Mood::Content, 15};
                drawCharacter(g.r, Cast::classmate(i).look, {p.x, p.y}, sp, 0.95f);
                Scenery::chairBack(g.r, p, 1.0f, Color::hex(chairColors[i]));
            });
        }
        dl.add(kPlayerDesk.y, [this] {
            Scenery::desk(g.r, {kPlayerDesk.x, kPlayerDesk.y - 54}, 1.0f, 2);
            Pose sp{Facing::Up, 0, false, g.time, 0, true, Mood::Content, 15};
            drawCharacter(g.r, g.save.look, kPlayerDesk, sp, 1.0f);
            Scenery::chairBack(g.r, kPlayerDesk, 1.0f, Color::hex(0xFFD24D));
        });
        dl.flush();
        // Sunlight from the window falls across the room.
        Scenery::sunbeams(r, {1060, 80, 172, 140}, {700, 300, 420, 260}, g.time, 0.1f);
    }

    void drawWallDecor() {
        Renderer& r = g.r;
        switch (subject_) {
            case Subject::Music:
                for (int i = 0; i < 3; ++i) {
                    float x = 1080 + i * 50, y = 40 + std::sin(g.time * 2 + i) * 4;
                    r.circle({x, y + 14}, 7, Pal::Purple);
                    r.rect({x + 5, y - 10, 3, 24}, Pal::Purple);
                }
                break;
            case Subject::Math:
                g.fonts.display.draw(r, "+ - x =", {1150, 22}, 34, Pal::Sky, Align::Center);
                break;
            case Subject::Science:
                r.circle({1110, 40}, 18, Pal::Gold);
                r.ring({1110, 40}, 28, 2, Pal::InkSoft);
                r.circle({1138, 40}, 5, Pal::Sky);
                r.circle({1190, 44}, 12, Pal::Coral);
                break;
            case Subject::Reading:
                for (int i = 0; i < 5; ++i) r.rect({1080 + i * 26.f, 22, 20, 44}, Color::hex(i % 2 ? 0x5BBE6A : 0xF486B8));
                break;
        }
    }

    void drawBoard() {
        Renderer& r = g.r;
        Rect b{250, 18, 780, 232};
        Rect frame{b.x - 12, b.y - 12, b.w + 24, b.h + 24};
        r.rect({frame.x + 5, frame.y + 8, frame.w, frame.h}, Color(0.12f, 0.06f, 0.16f, 0.18f));
        r.rectGradient(frame, Color::hex(0xB98455), Color::hex(0x95643D));
        r.pattern(Pattern::Grain, frame, {300, 40}, Color(0.35f, 0.18f, 0.05f, 0.3f));
        r.rect({frame.x, frame.y, frame.w, 2}, Color(1, 1, 1, 0.25f));
        r.rectGradient(b, Color::hex(0x35664F), Color::hex(0x2B5543));
        // Old chalk smudges and eraser swirls
        r.pattern(Pattern::Noise, b, {260, 200}, Color(1, 1, 1, 0.06f));
        for (int i = 0; i < 5; ++i) {
            Vec2 c{b.x + 80 + Scenery::hash01(i, 51) * (b.w - 160), b.y + 40 + Scenery::hash01(i, 52) * (b.h - 80)};
            r.arc(c, 30 + Scenery::hash01(i, 53) * 30, 10, PI * 0.1f, PI * 0.9f, Color(1, 1, 1, 0.025f));
        }
        r.rect({b.x, b.y, b.w, 4}, Color(0, 0, 0, 0.15f));
        // Chalk tray with chalk and an eraser
        r.rect({b.x - 4, b.y + b.h, b.w + 8, 10}, Color::hex(0x8C6040));
        r.rect({b.x - 4, b.y + b.h, b.w + 8, 2}, Color::hex(0xB98455));
        r.roundRect({b.x + 40, b.y + b.h - 4, 22, 5}, 2, Color(1, 1, 1, 0.95f));
        r.roundRect({b.x + 70, b.y + b.h - 4, 16, 5}, 2, Color::hex(0xFFE36E));
        r.roundRect({b.x + 92, b.y + b.h - 4, 14, 5}, 2, Color::hex(0xFF9CC2));
        r.roundRect({b.x + b.w - 90, b.y + b.h - 9, 46, 10}, 3, Color::hex(0x5B6BA8));
        r.rect({b.x + b.w - 90, b.y + b.h - 3, 46, 4}, Color::hex(0xE8E0D0));
        if (phase_ == Phase::Done) {
            g.fonts.display.draw(r, "Class is over!", {640, 100}, 48, Color(1, 1, 1, 0.9f), Align::Center);
            return;
        }
        Color chalk(1, 1, 1, 0.94f);
        g.fonts.bold.draw(r, "Question " + std::to_string(index_ + 1) + " of " + std::to_string(questions_.size()),
                          {b.x + 18, b.y + 10}, 19, Color(1, 1, 1, 0.6f));
        g.fonts.bold.draw(r, std::to_string(correct_) + " correct", {b.x + b.w - 18, b.y + 10}, 19, Color(1, 1, 1, 0.6f), Align::Right);

        // Low Focus makes the question wobble and blur.
        float lack = clampf((45 - focus_) / 45, 0, 1);
        float wob = lack * 5 * std::sin(g.time * 7);
        const std::string& text = q().text;
        float size = text.size() > 90 ? 28.f : 34.f;
        Vec2 tp{b.x + 30, b.y + 52 + wob};
        if (lack > 0) {
            for (int k = 0; k < 3; ++k) {
                Vec2 off{std::sin(g.time * 3 + k * 2) * 6 * lack, std::cos(g.time * 2.5f + k) * 4 * lack};
                g.fonts.bold.drawWrapped(r, text, tp + off, size, b.w - 60, chalk.withAlpha(0.25f * lack), Align::Center);
            }
        }
        g.fonts.bold.drawWrapped(r, text, tp, size, b.w - 60, chalk.withAlpha(0.94f - 0.4f * lack), Align::Center);

        if (!q().sound.empty() && phase_ == Phase::Asking) {
            if (Ui::button(g, {b.x + b.w / 2 - 110, b.y + 150, 220, 48}, "Play again", {Pal::Purple, Pal::Paper, 22})) playSound();
        }
        if (hintAvailable_ && phase_ == Phase::Asking && q().answers.size() > 2 && removed_ < 0) {
            std::string label = Cast::classmate(hintFriend_).name + "'s hint";
            if (Ui::button(g, {b.x + b.w - 200, b.y + 160, 180, 44}, label, {Pal::Pink, Pal::Paper, 19})) {
                std::vector<int> wrong;
                for (int i = 0; i < (int)q().answers.size(); ++i)
                    if (i != q().correct) wrong.push_back(i);
                removed_ = Rng::pick(wrong);
                hintAvailable_ = false;
                floaters_.push_back({Cast::classmate(hintFriend_).name + " whispers a hint!", {640, 300}, Pal::Pink});
            }
        }
        // Timer chalk line
        float f = phase_ == Phase::Asking ? timeLeft_ / questionTime_ : 0;
        Color tc = f > 0.35f ? Color::hex(0xFFF3B0) : Color::hex(0xFF9C8A);
        r.roundRect({b.x + 20, b.y + b.h - 16, (b.w - 40) * f, 8}, 4, tc);
    }

    void drawHud() {
        Renderer& r = g.r;
        Rect m{22, 22, 206, 22};
        g.fonts.display.draw(r, "Focus", {m.x, m.y - 2}, 22, Pal::Ink);
        Color fc = focus_ > 60 ? Pal::Teal : focus_ > 30 ? Pal::Gold : Pal::Red;
        Ui::meter(g, {m.x, m.y + 28, m.w, 20}, focus_ / 100.f, fc, Color(0, 0, 0, 0.12f));
        if (drainMult_ < 1) g.fonts.bold.draw(r, "Energized by lunch!", {m.x, m.y + 54}, 16, Pal::Teal);
        if (drainMult_ > 1) g.fonts.bold.draw(r, "Sugar crash...", {m.x, m.y + 54}, 16, Pal::Coral);
        if (tardy_) g.fonts.bold.draw(r, "Tardy (-1 star)", {m.x, m.y + 74}, 16, Pal::Red);
    }

    void drawVignette() {
        float lack = clampf((50 - focus_) / 50, 0, 1);
        if (lack <= 0) return;
        Color c(0.15f, 0.05f, 0.2f, 0.45f * lack);
        Renderer& r = g.r;
        r.rectGradient({0, 0, Renderer::W, 120}, c, c.withAlpha(0));
        r.rectGradient({0, 600, Renderer::W, 120}, c.withAlpha(0), c);
    }

    void drawDistraction(const Distraction& d) {
        Renderer& r = g.r;
        float s = d.dying >= 0 ? 1 + d.dying * 3 : std::min(1.f, d.age * 5);
        float a = d.dying >= 0 ? 1 - d.dying / 0.3f : 1.f;
        Vec2 p = d.pos;
        r.pushTransform(p, s);
        switch (d.kind) {
            case DKind::Airplane:
                r.triangle({-26, 4}, {26, 0}, {-18, -12}, Color(1, 1, 1, a));
                r.triangle({-26, 4}, {26, 0}, {-10, 10}, Color(0.85f, 0.88f, 0.95f, a));
                break;
            case DKind::Psst:
                Ui::bubble(g, {0, 30}, "Psst! Hey!", 120);
                break;
            case DKind::Bird: {
                float flap = std::sin(g.time * 14) * 6;
                r.circle({0, 0}, 14, Color::hex(0x5BA8FF, a));
                r.circle({10, -8}, 9, Color::hex(0x5BA8FF, a));
                r.triangle({17, -8}, {26, -5}, {17, -3}, Color::hex(0xFFB347, a));
                r.circle({12, -10}, 2, Color::hex(0x222222, a));
                r.triangle({-6, -2}, {6, -2}, {-2, -16 - flap}, Color::hex(0x3E86E0, a));
                g.fonts.bold.draw(r, "tweet!", {0, -44}, 18, Pal::Ink.withAlpha(a), Align::Center);
                break;
            }
            case DKind::Note:
                r.pushTransform({0, 0}, 1);
                r.rect({-20, -14, 40, 28}, Color::hex(0xFFF59D, a));
                r.line({-12, -4}, {12, -4}, 2, Pal::InkSoft.withAlpha(a));
                r.line({-12, 4}, {6, 4}, 2, Pal::InkSoft.withAlpha(a));
                r.popTransform();
                break;
            case DKind::Phone: {
                float buzz = std::sin(g.time * 60) * 2;
                r.roundRect({-12 + buzz, -20, 24, 40}, 5, Color::hex(0x2E2B33, a));
                r.roundRect({-9 + buzz, -16, 18, 28}, 3, Color::hex(0x7FE7FF, a));
                g.fonts.bold.draw(r, "bzzz", {0, -48}, 18, Pal::Ink.withAlpha(a), Align::Center);
                break;
            }
            case DKind::ClickMe: {
                float glow = 0.5f + 0.5f * std::sin(g.time * 8);
                r.circle({0, 0}, 40 + glow * 6, Pal::Gold.withAlpha(0.35f * a));
                r.roundRect({-46, -20, 92, 40}, 8, Color::hex(0xFFE36E, a));
                g.fonts.display.draw(r, "Click me!", {0, -14}, 20, Pal::Coral.withAlpha(a), Align::Center);
                break;
            }
            case DKind::Doodle:
                r.roundRect({-34, -28, 68, 56}, 4, Color(1, 1, 1, a));
                r.circle({0, 0}, 16, Pal::Gold.withAlpha(a));
                r.circle({-6, -4}, 3, Pal::Ink.withAlpha(a));
                r.circle({6, -4}, 3, Pal::Ink.withAlpha(a));
                r.arc({0, 2}, 8, 2.5f, 0.2f, PI - 0.2f, Pal::Ink.withAlpha(a));
                g.fonts.bold.draw(r, "LOL", {0, -54}, 18, Pal::Purple.withAlpha(a), Align::Center);
                break;
        }
        r.popTransform();
    }

    Rect answerRect(int i, int n) const {
        if (n <= 2) return {70.f + i * 580, 600, 560, 84};
        return {70.f + (i % 2) * 580, 548.f + (i / 2) * 86, 560, 76};
    }

    void drawAnswers() {
        Renderer& r = g.r;
        r.roundRect({50, 538, 1180, 178}, 22, Color(0.2f, 0.12f, 0.28f, 0.35f));
        static const Color colors[] = {Pal::Coral, Pal::Teal, Pal::Purple, Color::hex(0x3F8FD8)};
        int n = (int)q().answers.size();
        for (int i = 0; i < n; ++i) {
            Rect rc = answerRect(i, n);
            bool gone = i == removed_;
            Ui::ButtonStyle st{colors[i], Pal::Paper, q().answers[i].size() > 32 ? 22.f : 26.f, 18, true};
            if (Ui::button(g, rc, q().answers[i], st, !gone)) answer(i);
            if (phase_ != Phase::Asking) return;
        }
    }

    void drawFeedback() {
        Renderer& r = g.r;
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.25f));
        Rect p{240, 250, 800, 440};
        Ui::panel(g, p, Pal::Paper);
        Color head = lastRight_ ? Pal::Teal : Pal::Coral;
        std::string h = lastRight_ ? "Correct!" : (lastChoice_ < 0 ? "Time's up!" : "Not quite!");
        Ui::title(g, h, {640, p.y + 16}, 46, head);
        if (lastRight_) {
            for (int i = 0; i < 6; ++i) {
                float ang = i * PI / 3 + g.time * 2;
                g.r.star({640 + std::cos(ang) * 150, p.y + 44 + std::sin(ang) * 22}, 9, 4, Pal::Gold);
            }
        }
        float y = p.y + 82;
        if (!lastRight_) {
            g.fonts.bold.drawWrapped(r, "The answer was: " + q().answers[q().correct], {p.x + 40, y}, 24, p.w - 80, Pal::Ink, Align::Center);
            y += 44;
        }
        float factH = g.fonts.body.wrap(q().fact, 23, p.w - 128).size() * g.fonts.body.lineHeight(23) + 76;
        r.roundRect({p.x + 40, y, p.w - 80, factH}, 16, Color::hex(0xFFF3C4));
        g.fonts.display.draw(r, "Fun Fact!", {p.x + 64, y + 12}, 26, Pal::Coral);
        g.r.star({p.x + 200, y + 28}, 12, 5, Pal::Gold, g.time);
        g.fonts.body.drawWrapped(r, q().fact, {p.x + 64, y + 52}, 23, p.w - 128, Pal::Ink);
        bool last = index_ + 1 >= (int)questions_.size();
        if (Ui::button(g, {640 - 120, p.y + p.h - 78, 240, 60}, last ? "Finish" : "Next", {Pal::Purple}) ||
            g.input.pressed(Action::Confirm))
            next();
    }

    void drawSummary() {
        Renderer& r = g.r;
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.3f));
        Rect p{340, 160, 600, 460};
        Ui::panel(g, p, Pal::Paper);
        Ui::title(g, std::string(subjectName(subject_)) + " Class", {640, p.y + 20}, 44, Pal::Purple);
        g.fonts.bold.draw(r, "You got " + std::to_string(correct_) + " out of " + std::to_string(questions_.size()) + " right!",
                          {640, p.y + 90}, 28, Pal::Ink, Align::Center);
        Color gc = correct_ >= 7 ? Pal::Teal : correct_ >= 5 ? Pal::Gold : Pal::Coral;
        g.fonts.bold.draw(r, letterGrade(correct_), {642, p.y + 128}, 96, Pal::Shadow, Align::Center);
        g.fonts.bold.draw(r, letterGrade(correct_), {640, p.y + 124}, 96, gc, Align::Center);
        Ui::stars(g, {640, p.y + 285}, stars_, 3, 30);
        std::string note = tardy_ ? "You were Tardy, so you lost one star." :
                           correct_ >= 7 ? "Amazing focus!" : correct_ >= 5 ? "Nice work!" : "Every class is a chance to learn something new!";
        g.fonts.body.drawWrapped(r, note, {p.x + 40, p.y + 330}, 21, p.w - 80, Pal::InkSoft, Align::Center);
        if (Ui::button(g, {640 - 130, p.y + p.h - 82, 260, 62}, "Continue", {Pal::Coral})) {
            g.day.correct[(int)subject_] = correct_;
            g.day.tardy[(int)subject_] = tardy_;
            if (subject_ == Subject::Reading && correct_ >= 6) g.addFriendship(Theo, 20);
            if (subject_ == Subject::Music && correct_ >= 6) g.addFriendship(Leo, 20);
            g.finishStep();
        }
    }

    Subject subject_;
    std::vector<Question> questions_;
    int index_ = 0, correct_ = 0, stars_ = 0;
    int lastChoice_ = -1;
    bool lastRight_ = false;
    bool tardy_ = false;
    float focus_ = 100, drainMult_ = 1;
    float timeLeft_ = 20, questionTime_ = 20;
    float spawnT_ = 2, spawnEvery_ = 5;
    float animT_ = 0;
    std::vector<Distraction> distractions_;
    std::vector<Floater> floaters_;
    std::string teacherSay_;
    float teacherSayT_ = 0;
    int hintFriend_ = -1, removed_ = -1;
    bool hintAvailable_ = false;
};
}  // namespace

std::unique_ptr<Scene> makeClassScene(Game& g, Subject s) { return std::make_unique<ClassScene>(g, s); }
