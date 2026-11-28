#include "game/CharacterArt.h"
#include "game/Scenes.h"
#include "game/Ui.h"

namespace {
class ReportCardScene : public Scene {
public:
    explicit ReportCardScene(Game& g) : Scene(g) {
        day_ = g.save.dayNumber;
        today_ = g.day;
        stars_ = totalStars(today_);
        best_ = 0;
        for (auto& rep : g.save.reports) best_ = std::max(best_, rep.stars);
        newBest_ = !g.save.reports.empty() && stars_ > best_;
        g.finishDay();  // banks Stars, advances the Day Number and saves
        g.audio.play(Sfx::Star);
    }

    void update(float dt) override { t_ += dt; }

    void draw() override {
        Renderer& r = g.r;
        r.rectGradient({0, 0, Renderer::W, Renderer::H}, Color::hex(0xFFD6A5), Color::hex(0xFDB6C9));
        for (int i = 0; i < 20; ++i) {
            float x = std::fmod(i * 151.f, 1280.f), y = std::fmod(i * 83.f + t_ * 30, 760.f) - 20;
            r.star({x, y}, 7, 3, Color(1, 1, 1, 0.5f), t_ + i);
        }
        Rect card{140, 40, 760, 640};
        r.roundRect({card.x + 6, card.y + 10, card.w, card.h}, 14, Pal::Shadow);
        r.roundRect(card, 14, Color::hex(0xFFFDF5));
        for (int i = 0; i < 15; ++i) r.rect({card.x + 30, card.y + 120 + i * 34.f, card.w - 60, 1.5f}, Color::hex(0xCFE3F5));
        r.rect({card.x + 90, card.y, 2, card.h}, Color::hex(0xF5B5B5));

        Ui::title(g, "Report Card", {card.x + card.w / 2, card.y + 18}, 54, Pal::Purple);
        g.fonts.bold.draw(r, g.save.look.name + "  -  Day " + std::to_string(day_), {card.x + card.w / 2, card.y + 84}, 24, Pal::InkSoft, Align::Center);

        float y = card.y + 130;
        float colGrade = card.x + 420, colStars = card.x + 600;
        g.fonts.bold.draw(r, "Class", {card.x + 110, y}, 20, Pal::InkSoft);
        g.fonts.bold.draw(r, "Grade", {colGrade, y}, 20, Pal::InkSoft, Align::Center);
        g.fonts.bold.draw(r, "Stars", {colStars, y}, 20, Pal::InkSoft, Align::Center);
        y += 40;
        for (int i = 0; i < kSubjectCount; ++i) {
            int c = today_.correct[i];
            std::string label = subjectName((Subject)i);
            if (today_.tardy[i]) label += " (Tardy)";
            g.fonts.display.draw(r, label, {card.x + 110, y}, 26, Pal::Ink);
            std::string grade = c >= 0 ? letterGrade(c) : "-";
            Color gc = c >= 7 ? Pal::Teal : c >= 5 ? Color::hex(0xE0A020) : Pal::Coral;
            g.fonts.bold.draw(r, grade, {colGrade, y - 6}, 36, gc, Align::Center);
            g.fonts.body.draw(r, c >= 0 ? "(" + std::to_string(c) + "/8)" : "", {colGrade + 40, y + 4}, 18, Pal::InkSoft);
            Ui::stars(g, {colStars + 20, y + 16}, c >= 0 ? classStars(c, today_.tardy[i]) : 0, 3, 13);
            y += 48;
        }
        y += 6;
        int hall = 0;
        for (int h : today_.hallwayStars) hall += std::max(0, h);
        g.fonts.display.draw(r, "Hallway Runs", {card.x + 110, y}, 26, Pal::Ink);
        g.fonts.display.draw(r, std::to_string(hall) + " / 9", {colGrade, y}, 26, Pal::Ink, Align::Center);
        Ui::stars(g, {colStars + 20, y + 16}, std::min(3, (hall + 2) / 3), 3, 13);
        y += 48;
        g.fonts.display.draw(r, "Recess: " + (today_.recessGame.empty() ? std::string("-") : today_.recessGame), {card.x + 110, y}, 26, Pal::Ink);
        Ui::stars(g, {colStars + 20, y + 16}, std::max(0, today_.recessStars), 3, 13);
        y += 48;
        std::string lunch = today_.tray == TrayEffect::Balanced ? "Balanced Tray" : today_.tray == TrayEffect::SugarCrash ? "Sugar rush" : "Good lunch";
        g.fonts.display.draw(r, "Lunch: " + lunch, {card.x + 110, y}, 26, Pal::Ink);
        y += 60;

        // Totals
        r.roundRect({card.x + 110, y, card.w - 180, 70}, 16, Color::hex(0xFFF3C4));
        r.star({card.x + 150, y + 35}, 24, 10, Pal::Gold, t_);
        g.fonts.display.draw(r, "+" + std::to_string(stars_) + " Stars today!", {card.x + 186, y + 14}, 32, Pal::Ink);
        g.fonts.bold.draw(r, "Star Bank: " + std::to_string(g.save.starBank), {card.x + card.w - 90, y + 24}, 22, Pal::InkSoft, Align::Right);
        if (newBest_) g.fonts.display.draw(r, "New best day!", {card.x + card.w / 2, y + 78}, 24, Pal::Coral, Align::Center);

        // Friends panel
        Rect fp{930, 76, 280, 446};
        Ui::panel(g, fp, Pal::Paper);
        g.fonts.display.draw(r, "Friends", {fp.x + fp.w / 2, fp.y + 10}, 32, Pal::Purple, Align::Center);
        for (int i = 0; i < kClassmateCount; ++i) {
            float ry = fp.y + 56 + i * 63.f;
            drawCharacter(r, Cast::classmate(i).look, {fp.x + 40, ry + 56}, {Facing::Down, 0, false, g.time + i, 0, false, Mood::Happy}, 0.5f);
            g.fonts.bold.draw(r, Cast::classmate(i).name, {fp.x + 80, ry + 4}, 20, Pal::Ink);
            Ui::hearts(g, {fp.x + 80, ry + 32}, g.save.friendship[i], 14);
            if (today_.friendshipGained[i] > 0) g.fonts.bold.draw(r, "+", {fp.x + fp.w - 22, ry + 26}, 24, Pal::Pink);
        }

        if (Ui::button(g, {930, 544, 280, 70}, "Start Day " + std::to_string(g.save.dayNumber), {Pal::Teal, Pal::Paper, 30}))
            g.beginDay();
        if (Ui::button(g, {930, 628, 280, 54}, "Back to Title", {Pal::Purple, Pal::Paper, 22})) g.goToTitle();
    }

    bool pausable() const override { return false; }

private:
    DayState today_;
    int day_ = 1, stars_ = 0, best_ = 0;
    bool newBest_ = false;
    float t_ = 0;
};
}  // namespace

std::unique_ptr<Scene> makeReportCardScene(Game& g) { return std::make_unique<ReportCardScene>(g); }
