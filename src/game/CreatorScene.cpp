#include "game/CharacterArt.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
struct Tab {
    const char* label;
    std::vector<Category> sections;
};

const std::vector<Tab>& tabs() {
    static const std::vector<Tab> t = {
        {"Skin", {Category::Skin}},
        {"Hair", {Category::HairStyle, Category::HairColor}},
        {"Eyes", {Category::EyeShape, Category::EyeColor}},
        {"Makeup", {Category::Blush, Category::Lips, Category::Sparkle}},
        {"Top", {Category::Top, Category::TopColor}},
        {"Bottom", {Category::Bottom, Category::BottomColor}},
        {"Shoes", {Category::Shoes, Category::ShoeColor}},
        {"Extras", {Category::Accessory}},
    };
    return t;
}

class CreatorScene : public Scene {
public:
    explicit CreatorScene(Game& g) : Scene(g) { nameFocused_ = g.save.look.name.empty(); }
    bool wantsTextInput() const override { return nameFocused_; }

    void update(float dt) override {
        spin_ += dt;
        if (nameFocused_) {
            std::string& n = g.save.look.name;
            for (char c : g.input.typedText()) {
                if ((unsigned char)c >= 32 && (unsigned char)c < 127 && n.size() < 12) n += c;
            }
            if (g.input.backspacePressed() && !n.empty()) n.pop_back();
            if (g.input.pressed(Action::Confirm)) nameFocused_ = false;
        }
        if (!nameFocused_) {
            if (g.input.pressed(Action::Left)) facing_ = (facing_ + 3) % 4;
            if (g.input.pressed(Action::Right)) facing_ = (facing_ + 1) % 4;
        }
    }

    void draw() override {
        Renderer& r = g.r;
        r.rectGradient({0, 0, Renderer::W, Renderer::H}, Color::hex(0xFFE3EC), Color::hex(0xD9E8FF));
        for (int i = 0; i < 18; ++i) {
            float x = std::fmod(i * 173.f + g.time * 10, 1400.f) - 60, y = std::fmod(i * 97.f, 720.f);
            r.star({x, y}, 6 + (i % 3) * 3, 3, Color(1, 1, 1, 0.5f), g.time * 0.5f + i);
        }

        Ui::title(g, "Get Ready!", {40, 18}, 50, Pal::Purple, Align::Left);
        drawTabs();
        drawPreview();
        drawOptions();
        drawBottomBar();
        if (popup_) drawPopup();
    }

private:
    void drawTabs() {
        for (size_t i = 0; i < tabs().size(); ++i) {
            Rect rc{40, 100 + i * 66.f, 190, 56};
            bool sel = (int)i == tab_;
            Ui::ButtonStyle st{sel ? Pal::Purple : Pal::Paper, sel ? Pal::Paper : Pal::Ink, 24, 14};
            if (Ui::button(g, rc, tabs()[i].label, st) && !popup_) {
                tab_ = (int)i;
                nameFocused_ = false;
            }
        }
    }

    void drawPreview() {
        Renderer& r = g.r;
        Vec2 base{500, 560};
        r.ellipse({base.x, base.y + 10}, 150, 34, Color::hex(0xB9A3E3));
        r.ellipse({base.x, base.y}, 150, 34, Color::hex(0xD7C8F5));
        Pose p{(Facing)facingOrder()[facing_], 0, false, g.time};
        drawCharacter(r, g.save.look, base, p, 3.6f);

        // Rotate arrows
        if (Ui::button(g, {330, 600, 60, 54}, "<", {Pal::Teal}) && !popup_) facing_ = (facing_ + 3) % 4;
        if (Ui::button(g, {610, 600, 60, 54}, ">", {Pal::Teal}) && !popup_) facing_ = (facing_ + 1) % 4;

        // Name box
        Rect box{330, 96, 340, 54};
        r.roundRect({box.x, box.y + 3, box.w, box.h}, 14, Pal::Shadow);
        r.roundRect(box, 14, Pal::Paper);
        if (nameFocused_) r.roundRectOutline(box, 14, 3, Pal::Purple);
        const std::string& name = g.save.look.name;
        std::string shown = name.empty() && !nameFocused_ ? "Type your name" : name;
        Color col = name.empty() ? Pal::InkSoft : Pal::Ink;
        g.fonts.display.draw(r, shown, {box.x + box.w / 2, box.y + 7}, 32, col, Align::Center);
        if (nameFocused_ && std::fmod(g.time, 1.f) < 0.5f) {
            float w = g.fonts.display.measure(name, 32);
            r.rect({box.x + box.w / 2 + w / 2 + 3, box.y + 12, 3, 32}, Pal::Purple);
        }
        g.fonts.bold.draw(r, "Name", {box.x + 12, box.y - 26}, 20, Pal::InkSoft);
        if (Ui::hovered(g, box) && g.input.mousePressed() && !popup_) {
            nameFocused_ = true;
            g.input.consumeClick();
        } else if (g.input.mousePressed() && !Ui::hovered(g, box)) {
            nameFocused_ = false;
        }
    }

    static const int* facingOrder() {
        static const int order[4] = {(int)Facing::Down, (int)Facing::Right, (int)Facing::Up, (int)Facing::Left};
        return order;
    }

    void drawOptions() {
        Renderer& r = g.r;
        Rect panel{720, 96, 520, 500};
        Ui::panel(g, panel, Pal::Paper);
        float y = panel.y + 18;
        for (Category c : tabs()[tab_].sections) {
            g.fonts.display.draw(r, Catalog::categoryLabel(c), {panel.x + 22, y}, 26, Pal::Ink);
            y += 40;
            const auto& opts = Catalog::options(c);
            bool color = Catalog::isColorCategory(c);
            float x = panel.x + 22;
            float itemW = color ? 52.f : 150.f, itemH = color ? 52.f : 46.f, gap = color ? 10.f : 10.f;
            for (size_t i = 0; i < opts.size(); ++i) {
                if (x + itemW > panel.x + panel.w - 16) {
                    x = panel.x + 22;
                    y += itemH + gap;
                }
                Rect rc{x, y, itemW, itemH};
                bool sel = g.save.look[c] == (int)i;
                bool locked = !Catalog::isUnlocked(opts[i], g.save.unlocked);
                bool hov = Ui::hovered(g, rc) && !popup_;
                if (color) {
                    Vec2 cc = rc.center();
                    Color col = Catalog::color(c, (int)i, g.time);
                    if (sel) r.circle(cc, 26, Pal::Purple);
                    r.circle(cc, hov ? 23 : 21, Pal::Paper);
                    if (col.a <= 0.01f) {
                        r.circle(cc, 18, Color::hex(0xEDE7F2));
                        r.line({cc.x - 10, cc.y + 10}, {cc.x + 10, cc.y - 10}, 3, Pal::Red);
                    } else {
                        r.circle(cc, 18, col.withAlpha(1));
                    }
                } else {
                    r.roundRect(rc, 12, sel ? Pal::Purple : hov ? Color::hex(0xF1EAFB) : Color::hex(0xF6F1EA));
                    g.fonts.bold.draw(r, opts[i].label, {rc.x + rc.w / 2, rc.y + 10}, 19, sel ? Pal::Paper : Pal::Ink, Align::Center);
                }
                if (locked) {
                    Vec2 lp{rc.x + rc.w - 8, rc.y + 6};
                    r.roundRect({lp.x - 22, lp.y - 8, 34, 20}, 8, Pal::Ink);
                    r.star({lp.x - 12, lp.y + 2}, 6, 2.6f, Pal::Gold);
                    g.fonts.bold.draw(r, std::to_string(opts[i].price), {lp.x - 4, lp.y - 9}, 15, Pal::Paper);
                }
                if (hov && g.input.mousePressed()) {
                    g.input.consumeClick();
                    g.audio.play(Sfx::Pop);
                    nameFocused_ = false;
                    if (locked) {
                        popup_ = true;
                        popupCat_ = c;
                        popupPrev_ = g.save.look[c];
                        popupIndex_ = (int)i;
                    }
                    g.save.look[c] = (int)i;  // try it on
                }
                x += itemW + gap;
            }
            y += itemH + 26;
        }
        if (tabs()[tab_].sections[0] == Category::Top && g.save.look[Category::Top] == Catalog::indexOf(Category::Top, "top.dress"))
            g.fonts.body.draw(r, "Tip: a dress covers your bottom clothes.", {panel.x + 22, panel.y + panel.h - 40}, 18, Pal::InkSoft);
    }

    void drawBottomBar() {
        Renderer& r = g.r;
        // Star Bank
        Rect bank{40, 640, 250, 56};
        r.roundRect(bank, 16, Pal::Ink);
        r.star({bank.x + 32, bank.y + 28}, 18, 8, Pal::Gold, g.time * 0.5f);
        g.fonts.display.draw(r, std::to_string(g.save.starBank) + " in Star Bank", {bank.x + 60, bank.y + 10}, 24, Pal::Paper);

        if (Ui::button(g, {720, 624, 230, 64}, "Randomize", {Pal::Teal}) && !popup_) {
            std::string name = g.save.look.name;
            g.save.look = Catalog::randomize(g.save.unlocked, g.rng);
            g.save.look.name = name;
            g.audio.play(Sfx::Whoosh);
        }
        bool hasName = !g.save.look.name.empty();
        if (Ui::button(g, {970, 624, 270, 64}, hasName ? "Ready for school!" : "Type a name first", {Pal::Coral, Pal::Paper, 26},
                       hasName) && !popup_) {
            g.saveGame();
            g.finishStep();
        }
    }

    void drawPopup() {
        Renderer& r = g.r;
        const Option& o = Catalog::options(popupCat_)[popupIndex_];
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.05f, 0.15f, 0.35f));
        Rect p{360, 190, 560, 320};
        Ui::panel(g, p);
        bool afford = g.save.starBank >= o.price;
        g.fonts.display.draw(r, o.label, {640, p.y + 26}, 40, Pal::Purple, Align::Center);
        std::string msg = afford ? "Unlock it for " + std::to_string(o.price) + " stars? You have " + std::to_string(g.save.starBank) + "."
                                 : "This costs " + std::to_string(o.price) + " stars. You have " + std::to_string(g.save.starBank) +
                                       ". Earn more in class, in the hallway, and at recess!";
        g.fonts.body.drawWrapped(r, msg, {p.x + 40, p.y + 100}, 23, p.w - 80, Pal::Ink, Align::Center);
        if (afford) {
            if (Ui::button(g, {p.x + 40, p.y + 220, 220, 64}, "Unlock!", {Pal::Coral})) {
                g.save.starBank -= o.price;
                g.save.unlocked.insert(o.id);
                g.saveGame();
                g.audio.play(Sfx::Unlock);
                g.toast("Unlocked " + o.label + "!", Pal::Purple);
                popup_ = false;
            }
            if (Ui::button(g, {p.x + 300, p.y + 220, 220, 64}, "Not now", {Pal::Teal})) {
                g.save.look[popupCat_] = popupPrev_;
                popup_ = false;
            }
        } else if (Ui::button(g, {p.x + 170, p.y + 220, 220, 64}, "Okay", {Pal::Teal})) {
            g.save.look[popupCat_] = popupPrev_;
            popup_ = false;
        }
    }

    int tab_ = 0;
    int facing_ = 0;
    float spin_ = 0;
    bool nameFocused_ = false;
    bool popup_ = false;
    Category popupCat_ = Category::Skin;
    int popupPrev_ = 0, popupIndex_ = 0;
};
}  // namespace

std::unique_ptr<Scene> makeCreatorScene(Game& g) { return std::make_unique<CreatorScene>(g); }
