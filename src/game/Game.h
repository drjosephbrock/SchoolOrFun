#pragma once
#include "engine/Audio.h"
#include "engine/Font.h"
#include "engine/Input.h"
#include "engine/Renderer.h"
#include "game/Day.h"
#include "game/Questions.h"
#include <SDL3/SDL.h>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

class Game;

class Scene {
public:
    explicit Scene(Game& g) : g(g) {}
    virtual ~Scene() = default;
    virtual void update(float dt) = 0;
    virtual void draw() = 0;
    virtual bool wantsTextInput() const { return false; }
    virtual bool pausable() const { return true; }

protected:
    Game& g;
};

class Game {
public:
    bool init();
    void run();
    // Debug/screenshot scripting from the command line (see README).
    void parseArgs(int argc, char** argv);
    bool scripted() const { return scripted_; }
    void shutdown();

    // --- Shared systems ---
    Renderer r;
    Audio audio;
    Input input;
    Fonts fonts;
    QuestionBank questions;
    SaveData save;
    DayState day;
    std::mt19937 rng{std::random_device{}()};
    float time = 0.f;
    bool uiActive = true;  // false while fading/paused so scene buttons ignore clicks

    // --- Flow ---
    void goToTitle();
    void startNewGame();
    void continueGame();
    void beginDay();      // reset DayState and open the Character Creator
    void finishStep();    // move to the next Period in the schedule
    void finishDay();     // bank stars, bump the Day Number, save
    void changeScene(std::unique_ptr<Scene> s, const std::string& cardTitle = "", const std::string& cardSub = "");

    // --- Helpers used by scenes ---
    void addFriendship(int classmate, int points, bool announce = true);
    void toast(const std::string& text, Color c = Color::hex(0x3B2F4A));
    void saveGame();
    // Draws assets/sprites/<name>.png into dst if present; returns false otherwise.
    bool drawSprite(const std::string& name, const Rect& dst, Color tint = {1, 1, 1, 1});
    std::string assetPath(const std::string& rel) const { return assetsDir_ + rel; }

private:
    void frame(float dt);
    void startStep();
    void drawOverlay();

    SDL_Window* window_ = nullptr;
    SDL_GLContext gl_ = nullptr;
    std::string assetsDir_;
    std::unique_ptr<Scene> scene_, next_;
    bool running_ = true;
    bool paused_ = false;
    bool textInputOn_ = false;

    // Scene transition: fade out -> (title card) -> fade in.
    enum class Fade { None, Out, Card, In } fade_ = Fade::None;
    float fadeT_ = 0.f;
    std::string cardTitle_, cardSub_;

    // Debug script
    struct ScriptEvent { int frame; int kind; Vec2 pos; int action; bool down; std::string path; };
    std::vector<ScriptEvent> script_;
    int frameNo_ = 0, startStep_ = -1;
    std::string startGame_;
    bool scripted_ = false;
    int monkeyFrames_ = 0;  // random-input stress test length
    std::string logPath_;
    std::vector<std::string> log_;
    void runScript();
    void saveScreenshot(const std::string& path, int pw, int ph);
    int pixelW_ = 1280, pixelH_ = 720;

    struct Toast { std::string text; Color color; float t; };
    std::vector<Toast> toasts_;
    std::map<std::string, Texture> sprites_;
};
