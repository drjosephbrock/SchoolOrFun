#include "game/Playground.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
enum Group { FruitVeg = 0, Grain, Protein, Dairy, Treat };
const char* kGroupNames[] = {"Fruit & Veggies", "Grains", "Protein", "Dairy", "Treat"};
const Color kGroupColors[] = {Color::hex(0x5BBE6A), Color::hex(0xE0A84F), Color::hex(0xE5484D), Color::hex(0x6CC4F2),
                              Color::hex(0xF486B8)};

struct Food { const char* name; Group group; int icon; };
const std::vector<Food>& menu() {
    static const std::vector<Food> m = {
        {"Apple", FruitVeg, 0},   {"Salad", FruitVeg, 1},     {"Carrots", FruitVeg, 2},  {"Bread Roll", Grain, 3},
        {"Pizza Slice", Grain, 4}, {"Pasta", Grain, 5},        {"Chicken", Protein, 6},   {"Bean Burrito", Protein, 7},
        {"Milk", Dairy, 8},        {"Yogurt", Dairy, 9},       {"Cookie", Treat, 10},     {"Cupcake", Treat, 11},
    };
    return m;
}

void drawFood(Renderer& r, int icon, Vec2 c, float s) {
    switch (icon) {
        case 0:
            r.circle(c, 18 * s, Color::hex(0xE5484D));
            r.circle({c.x - 6 * s, c.y - 6 * s}, 5 * s, Color(1, 1, 1, 0.35f));
            r.rect({c.x - 1.5f * s, c.y - 26 * s, 3 * s, 10 * s}, Color::hex(0x7A4A2A));
            r.ellipse({c.x + 7 * s, c.y - 22 * s}, 7 * s, 3.5f * s, Color::hex(0x5BBE6A));
            break;
        case 1:
            r.ellipse({c.x, c.y + 6 * s}, 24 * s, 12 * s, Color::hex(0xF4F1EA));
            for (int i = 0; i < 5; ++i) r.circle({c.x - 14 * s + i * 7 * s, c.y - 2 * s + (i % 2) * 3 * s}, 8 * s, Color::hex(i % 2 ? 0x6DBE5B : 0x4E9F55));
            r.circle({c.x + 6 * s, c.y - 4 * s}, 4 * s, Color::hex(0xE5484D));
            break;
        case 2:
            for (int i = 0; i < 3; ++i) {
                float x = c.x - 12 * s + i * 12 * s;
                r.triangle({x - 5 * s, c.y - 14 * s}, {x + 5 * s, c.y - 14 * s}, {x, c.y + 18 * s}, Color::hex(0xF5913E));
                r.triangle({x - 3 * s, c.y - 14 * s}, {x + 3 * s, c.y - 14 * s}, {x, c.y - 24 * s}, Color::hex(0x5BBE6A));
            }
            break;
        case 3:
            r.ellipse(c, 22 * s, 15 * s, Color::hex(0xD9A35F));
            r.ellipse({c.x, c.y - 4 * s}, 16 * s, 8 * s, Color::hex(0xE8BC7A));
            break;
        case 4:
            r.triangle({c.x - 20 * s, c.y - 16 * s}, {c.x + 20 * s, c.y - 16 * s}, {c.x, c.y + 22 * s}, Color::hex(0xF7D154));
            r.rect({c.x - 21 * s, c.y - 21 * s, 42 * s, 7 * s}, Color::hex(0xD9A35F));
            r.circle({c.x - 6 * s, c.y - 6 * s}, 4 * s, Color::hex(0xD0413E));
            r.circle({c.x + 5 * s, c.y + 2 * s}, 4 * s, Color::hex(0xD0413E));
            break;
        case 5:
            r.ellipse({c.x, c.y + 6 * s}, 24 * s, 12 * s, Color::hex(0xF4F1EA));
            for (int i = 0; i < 4; ++i) r.arc({c.x - 10 * s + i * 7 * s, c.y}, 6 * s, 3 * s, PI, 2 * PI, Color::hex(0xF7D154));
            r.circle({c.x, c.y - 2 * s}, 6 * s, Color::hex(0xD0413E));
            break;
        case 6:
            r.ellipse({c.x - 4 * s, c.y}, 16 * s, 13 * s, Color::hex(0xB8743C));
            r.line({c.x + 8 * s, c.y + 4 * s}, {c.x + 22 * s, c.y + 14 * s}, 5 * s, Color::hex(0xF4F1EA));
            r.circle({c.x + 23 * s, c.y + 15 * s}, 4 * s, Color::hex(0xF4F1EA));
            break;
        case 7:
            r.roundRect({c.x - 24 * s, c.y - 11 * s, 48 * s, 22 * s}, 11 * s, Color::hex(0xEBCB8B));
            r.ellipse({c.x + 20 * s, c.y}, 6 * s, 10 * s, Color::hex(0x8A5A3C));
            break;
        case 8:
            r.rect({c.x - 12 * s, c.y - 12 * s, 24 * s, 32 * s}, Color::hex(0xF4F1EA));
            r.triangle({c.x - 12 * s, c.y - 12 * s}, {c.x + 12 * s, c.y - 12 * s}, {c.x, c.y - 24 * s}, Color::hex(0x6CC4F2));
            r.rect({c.x - 12 * s, c.y, 24 * s, 8 * s}, Color::hex(0x6CC4F2));
            break;
        case 9:
            r.quad({c.x - 14 * s, c.y - 12 * s}, {c.x + 14 * s, c.y - 12 * s}, {c.x + 10 * s, c.y + 16 * s}, {c.x - 10 * s, c.y + 16 * s}, Color::hex(0xF486B8));
            r.ellipse({c.x, c.y - 12 * s}, 15 * s, 4 * s, Color::hex(0xFFE3EC));
            break;
        case 10:
            r.circle(c, 18 * s, Color::hex(0xD49A6A));
            for (int i = 0; i < 5; ++i) r.circle({c.x + std::cos(i * 1.3f) * 9 * s, c.y + std::sin(i * 1.3f) * 9 * s}, 2.8f * s, Color::hex(0x4A2C1A));
            break;
        default:
            r.quad({c.x - 14 * s, c.y}, {c.x + 14 * s, c.y}, {c.x + 10 * s, c.y + 18 * s}, {c.x - 10 * s, c.y + 18 * s}, Color::hex(0x6CC4F2));
            r.circle({c.x - 7 * s, c.y - 4 * s}, 9 * s, Color::hex(0xFFE3EC));
            r.circle({c.x + 7 * s, c.y - 4 * s}, 9 * s, Color::hex(0xFFE3EC));
            r.circle({c.x, c.y - 11 * s}, 9 * s, Color::hex(0xFFE3EC));
            r.circle({c.x, c.y - 20 * s}, 4 * s, Color::hex(0xE5484D));
            break;
    }
}

struct Seat { int kid; Vec2 pos; };

class LunchScene : public Scene {
public:
    explicit LunchScene(Game& g) : Scene(g) {
        Vec2 tables[3] = {{280, 420}, {640, 420}, {1000, 420}};
        int order[6] = {Maya, Jayden, Priya, Leo, Theo, Sofia};
        for (int t = 0; t < 3; ++t)
            for (int k = 0; k < 2; ++k) seats_.push_back({order[t * 2 + k], tables[t] + Vec2{k == 0 ? -70.f : 70.f, -34}});
        me_.pos = {640, 660};
        me_.facing = Facing::Up;
    }

    void update(float dt) override {
        if (phase_ != Phase::Room) return;
        float speed = g.input.down(Action::Sprint) ? 280.f : 190.f;
        me_.step(g.input.moveVector(), speed, {40, 500, 1200, 190}, dt);
        near_ = -1;
        float bd = 120;
        for (size_t i = 0; i < seats_.size(); ++i) {
            float d = dist(me_.pos, seats_[i].pos + Vec2{0, 110});
            if (d < bd) { bd = d; near_ = (int)i; }
        }
        if (near_ >= 0 && g.input.pressed(Action::Interact)) sit(near_);
    }

    void draw() override {
        switch (phase_) {
            case Phase::Tray: drawTray(); break;
            case Phase::TrayResult: drawTray(); drawTrayResult(); break;
            case Phase::Room: drawRoom(); break;
            case Phase::Chat: drawRoom(); drawChat(); break;
        }
    }

private:
    enum class Phase { Tray, TrayResult, Room, Chat } phase_ = Phase::Tray;

    void drawTray() {
        Renderer& r = g.r;
        r.rectGradient({0, 0, Renderer::W, Renderer::H}, Color::hex(0xFFF1D6), Color::hex(0xF7DDB5));
        r.rect({0, 0, Renderer::W, 70}, Color::hex(0x5FA8A0));
        Ui::title(g, "Lunch Line", {40, 8}, 46, Pal::Paper, Align::Left);
        g.fonts.bold.draw(r, "Pick up to 4 foods. Try one from each food group for a Balanced Tray!", {640, 84}, 22, Pal::Ink, Align::Center);

        // Food counter
        r.roundRect({40, 120, 1200, 380}, 20, Color::hex(0xB9C6D3));
        r.roundRect({50, 128, 1180, 362}, 16, Color::hex(0xE4ECF3));
        const auto& m = menu();
        for (size_t i = 0; i < m.size(); ++i) {
            Rect card{70 + (i % 6) * 192.f, 145 + (i / 6) * 172.f, 176, 156};
            bool hov = Ui::hovered(g, card) && phase_ == Phase::Tray;
            bool full = picks_.size() >= 4;
            r.roundRect({card.x, card.y + 4, card.w, card.h}, 14, Pal::Shadow);
            r.roundRect(card, 14, hov && !full ? Pal::Paper : Color::hex(0xFBF8F2));
            r.roundRect({card.x, card.y + card.h - 30, card.w, 30}, 14, kGroupColors[m[i].group].withAlpha(0.85f));
            drawFood(r, m[i].icon, {card.x + card.w / 2, card.y + 56}, hov ? 1.7f : 1.55f);
            g.fonts.bold.draw(r, m[i].name, {card.x + card.w / 2, card.y + 92}, 20, Pal::Ink, Align::Center);
            g.fonts.bold.draw(r, kGroupNames[m[i].group], {card.x + card.w / 2, card.y + card.h - 27}, 16, Pal::Paper, Align::Center);
            if (hov && !full && g.input.mousePressed()) {
                g.input.consumeClick();
                picks_.push_back((int)i);
                g.audio.play(Sfx::Pop);
            }
        }

        // Tray
        Rect tray{240, 520, 640, 170};
        r.roundRect({tray.x, tray.y + 6, tray.w, tray.h}, 22, Pal::Shadow);
        r.roundRect(tray, 22, Color::hex(0xF2A65A));
        for (int s = 0; s < 4; ++s) {
            Rect slot{tray.x + 20 + s * 152.f, tray.y + 18, 140, 134};
            r.roundRect(slot, 16, Color::hex(0xF8C58C));
            if (s < (int)picks_.size()) {
                const Food& f = m[picks_[s]];
                bool hov = Ui::hovered(g, slot) && phase_ == Phase::Tray;
                drawFood(r, f.icon, {slot.x + 70, slot.y + 56}, 1.5f);
                g.fonts.bold.draw(r, hov ? "Remove" : f.name, {slot.x + 70, slot.y + 98}, 18, hov ? Pal::Red : Pal::Ink, Align::Center);
                if (hov && g.input.mousePressed()) {
                    g.input.consumeClick();
                    picks_.erase(picks_.begin() + s);
                    g.audio.play(Sfx::Click);
                    break;
                }
            }
        }
        // Food group checklist
        bool have[5] = {};
        for (int p : picks_) have[m[p].group] = true;
        for (int gi = 0; gi < 4; ++gi) {
            Vec2 c{920, 540.f + gi * 30};
            r.circle({c.x, c.y + 12}, 10, have[gi] ? kGroupColors[gi] : Color(0, 0, 0, 0.12f));
            g.fonts.bold.draw(r, kGroupNames[gi], {c.x + 18, c.y}, 19, have[gi] ? Pal::Ink : Pal::InkSoft);
        }
        if (phase_ == Phase::Tray &&
            Ui::button(g, {1080, 620, 160, 64}, "Done", {Pal::Coral}, !picks_.empty())) {
            evaluateTray();
        }
    }

    void evaluateTray() {
        const auto& m = menu();
        bool have[5] = {};
        int treats = 0;
        for (int p : picks_) {
            have[m[p].group] = true;
            if (m[p].group == Treat) ++treats;
        }
        missing_.clear();
        for (int gi = 0; gi < 4; ++gi)
            if (!have[gi]) missing_.push_back(kGroupNames[gi]);
        if (treats >= 2) g.day.tray = TrayEffect::SugarCrash;
        else if (missing_.empty()) g.day.tray = TrayEffect::Balanced;
        else g.day.tray = TrayEffect::Normal;
        g.audio.play(g.day.tray == TrayEffect::Balanced ? Sfx::Star : Sfx::Pop);
        phase_ = Phase::TrayResult;
    }

    void drawTrayResult() {
        Renderer& r = g.r;
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.35f));
        Rect p{340, 170, 600, 360};
        Ui::panel(g, p);
        std::string title, body;
        switch (g.day.tray) {
            case TrayEffect::Balanced:
                title = "Balanced Tray!";
                body = "Something from every food group! Your brain gets steady energy, so your Focus will drain slower in Reading class.";
                break;
            case TrayEffect::SugarCrash:
                title = "Sugar rush...";
                body = "Lots of treats taste great, but sugar energy fades fast. Your Focus may drain faster in Reading class.";
                break;
            default: {
                title = "Yum!";
                body = "A good lunch! Next time, try adding: ";
                for (size_t i = 0; i < missing_.size(); ++i) body += (i ? ", " : "") + missing_[i];
                body += ".";
                break;
            }
        }
        Ui::title(g, title, {640, p.y + 26}, 50, g.day.tray == TrayEffect::SugarCrash ? Pal::Coral : Pal::Teal);
        g.fonts.body.drawWrapped(r, body, {p.x + 40, p.y + 110}, 23, p.w - 80, Pal::Ink, Align::Center);
        if (Ui::button(g, {640 - 130, p.y + p.h - 84, 260, 62}, "Find a seat", {Pal::Purple})) phase_ = Phase::Room;
    }

    void drawRoom() {
        Renderer& r = g.r;
        if (!g.drawSprite("cafeteria", {0, 0, Renderer::W, Renderer::H})) {
            Scenery::cafeteria(r, g.time);
            r.roundRect({520, 126, 240, 48}, 12, Color::hex(0x3F8F82));
            r.roundRect({524, 128, 232, 42}, 10, Color::hex(0x4FA897));
            g.fonts.display.draw(r, "CAFETERIA", {640, 130}, 32, Pal::Paper, Align::Center);
        }
        DepthList dl;
        for (int t = 0; t < 3; ++t) {
            Vec2 c{280.f + t * 360, 420};
            dl.add(c.y, [this, c] { Scenery::table(g.r, {c.x - 150, c.y - 30, 300, 70}); });
        }
        for (const Seat& s : seats_) {
            dl.add(s.pos.y, [this, &s] {
                drawCharacter(g.r, Cast::classmate(s.kid).look, s.pos, {Facing::Down, 0, false, g.time + s.kid, 0, true}, 0.9f);
            });
        }
        dl.add(me_.pos.y, [this] {
            if (phase_ == Phase::Chat) {
                Vec2 p = seats_[chatSeat_].pos + Vec2{0, 120};
                drawCharacter(g.r, g.save.look, p, {Facing::Up, 0, false, g.time, 0, true}, 0.9f);
            } else {
                drawCharacter(g.r, g.save.look, me_.pos, me_.pose(g.time), 0.9f);
            }
        });
        dl.flush();
        for (const Seat& s : seats_) {
            Vec2 hp{s.pos.x - 36, s.pos.y - 118};
            g.fonts.bold.draw(r, Cast::classmate(s.kid).name, {s.pos.x, hp.y - 24}, 18, Pal::Ink, Align::Center);
            Ui::hearts(g, hp, g.save.friendship[s.kid], 12);
        }
        if (phase_ == Phase::Room) {
            if (near_ >= 0) Ui::prompt(g, me_.pos + Vec2{0, -100}, "SPACE: Sit with " + Cast::classmate(seats_[near_].kid).name);
            Rect hint{340, 20, 600, 46};
            r.roundRect(hint, 14, Pal::Ink.withAlpha(0.8f));
            g.fonts.bold.draw(r, "Who will you sit with today?", {640, hint.y + 11}, 21, Pal::Paper, Align::Center);
        }
    }

    void sit(int seat) {
        chatSeat_ = seat;
        int kid = seats_[seat].kid;
        const auto& list = Cast::chats(kid);
        chat_ = &list[(g.save.dayNumber - 1) % list.size()];
        replyOrder_ = {0, 1, 2};
        Rng::shuffle(replyOrder_);
        chosen_ = -1;
        phase_ = Phase::Chat;
        g.audio.play(Sfx::Pop);
    }

    void drawChat() {
        Renderer& r = g.r;
        int kid = seats_[chatSeat_].kid;
        const Classmate& c = Cast::classmate(kid);
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.3f));
        Rect p{90, 300, 1100, 400};
        Ui::panel(g, p);
        // Portrait
        r.circle({220, 420}, 95, Color::hex(0xEDE3FA));
        Pose pp{Facing::Down, 0, false, g.time};
        if (g.save.friendship[kid] >= 200) pp.mood = Mood::Happy;  // close friends beam at you
        drawCharacter(r, c.look, {220, 560}, pp, 2.0f);
        r.roundRect({120, 610, 200, 70}, 14, Pal::Paper);
        g.fonts.display.draw(r, c.name, {220, 612}, 28, Pal::Purple, Align::Center);
        Ui::hearts(g, {152, 650}, g.save.friendship[kid], 14);
        float tw = g.fonts.bold.measure(c.traitLabel, 18) + 24;
        r.roundRect({220 - tw / 2, 500, tw, 28}, 14, Pal::Purple);
        g.fonts.bold.draw(r, c.traitLabel, {220, 502}, 18, Pal::Paper, Align::Center);

        float x = 360, w = 800;
        if (chosen_ < 0) {
            g.fonts.body.drawWrapped(r, "\"" + chat_->line + "\"", {x, p.y + 30}, 25, w, Pal::Ink);
            for (int i = 0; i < 3; ++i) {
                const Reply& rep = chat_->replies[replyOrder_[i]];
                if (Ui::button(g, {x, p.y + 150 + i * 76.f, w, 64}, rep.text, {Pal::Teal, Pal::Paper, 22, 14, true})) {
                    chosen_ = replyOrder_[i];
                    g.addFriendship(kid, rep.points);
                    g.audio.play(rep.points >= 40 ? Sfx::Heart : Sfx::Pop);
                }
            }
        } else {
            const Reply& rep = chat_->replies[chosen_];
            g.fonts.bold.drawWrapped(r, "You: \"" + rep.text + "\"", {x, p.y + 30}, 22, w, Pal::InkSoft);
            g.fonts.body.drawWrapped(r, c.name + ": \"" + rep.response + "\"", {x, p.y + 110}, 25, w, Pal::Ink);
            std::string result = rep.points >= 40 ? c.name + " really liked that!" : rep.points >= 20 ? c.name + " smiled." : "Hmm, that was a little awkward.";
            g.fonts.display.draw(r, result, {x, p.y + 230}, 26, rep.points >= 40 ? Pal::Pink : Pal::InkSoft);
            if (Ui::button(g, {x + w - 260, p.y + p.h - 90, 260, 62}, "Finish lunch", {Pal::Coral})) {
                g.audio.play(Sfx::Bell);
                g.finishStep();
            }
        }
    }

    std::vector<int> picks_;
    std::vector<std::string> missing_;
    std::vector<Seat> seats_;
    Walker2D me_;
    int near_ = -1, chatSeat_ = 0, chosen_ = -1;
    const Chat* chat_ = nullptr;
    std::vector<int> replyOrder_;
};
}  // namespace

std::unique_ptr<Scene> makeLunchScene(Game& g) { return std::make_unique<LunchScene>(g); }
