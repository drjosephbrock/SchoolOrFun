#include "game/Game.h"
#include "game/Scenes.h"
#include "game/Ui.h"
#include <SDL3/SDL_opengl.h>
#include <stb/stb_image.h>
#include <cstring>

bool Game::init() {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    window_ = SDL_CreateWindow("SchoolOrFun", 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) {  // retry without multisampling
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
        window_ = SDL_CreateWindow("SchoolOrFun", 1280, 720, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    }
    if (!window_) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SchoolOrFun", SDL_GetError(), nullptr);
        return false;
    }
    SDL_SetWindowMinimumSize(window_, 640, 360);
    gl_ = SDL_GL_CreateContext(window_);
    if (!gl_) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SchoolOrFun", "This computer needs OpenGL 3.3 to run the game.", window_);
        return false;
    }
    SDL_GL_SetSwapInterval(scripted_ ? 0 : 1);  // scripted runs go as fast as possible
    if (!r.init()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SchoolOrFun", "Could not start the renderer.", window_);
        return false;
    }

    const char* base = SDL_GetBasePath();
    assetsDir_ = std::string(base ? base : "") + "assets/";
    if (!fonts.display.load(r, assetPath("fonts/Sniglet-ExtraBold.ttf")) ||
        !fonts.body.load(r, assetPath("fonts/AtkinsonHyperlegible-Regular.ttf")) ||
        !fonts.bold.load(r, assetPath("fonts/AtkinsonHyperlegible-Bold.ttf"))) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SchoolOrFun",
                                 "Could not find the assets folder next to the game. Please keep 'assets' beside SchoolOrFun.exe.", window_);
        return false;
    }
    int n = questions.load(assetPath("questions"));
    SDL_Log("Loaded %d questions", n);
    audio.init();
    if (!SaveFile::load(save)) save = SaveData{};
    goToTitle();
    return true;
}

void Game::shutdown() {
    if (!logPath_.empty()) {
        if (FILE* f = std::fopen(logPath_.c_str(), "w")) {
            for (auto& l : log_) std::fprintf(f, "%s\n", l.c_str());
            std::fclose(f);
        }
    }
    scene_.reset();
    next_.reset();
    audio.shutdown();
    if (gl_) SDL_GL_DestroyContext(gl_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

void Game::run() {
    Uint64 last = SDL_GetTicksNS();
    while (running_) {
        Uint64 now = SDL_GetTicksNS();
        float dt = std::min(0.05f, (now - last) / 1e9f);
        if (scripted_) dt = 1.f / 60.f;
        last = now;

        input.beginFrame();
        if (scripted_) runScript();
        int ww, wh, pw, ph;
        SDL_GetWindowSize(window_, &ww, &wh);
        SDL_GetWindowSizeInPixels(window_, &pw, &ph);
        float sx = ww > 0 ? (float)pw / ww : 1.f, sy = wh > 0 ? (float)ph / wh : 1.f;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running_ = false;
            Vec2 vm = input.mouse();
            if (e.type == SDL_EVENT_MOUSE_MOTION) vm = r.toVirtual({e.motion.x * sx, e.motion.y * sy});
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP)
                vm = r.toVirtual({e.button.x * sx, e.button.y * sy});
            input.handleEvent(e, vm);
        }

        bool wantText = scene_ && scene_->wantsTextInput() && !paused_;
        if (wantText != textInputOn_) {
            textInputOn_ = wantText;
            if (wantText) SDL_StartTextInput(window_);
            else SDL_StopTextInput(window_);
        }

        r.beginFrame(pw, ph, Color::hex(0x2A2238));
        frame(dt);
        r.endFrame();
        pixelW_ = pw;
        pixelH_ = ph;
        if (scripted_) {
            for (auto& ev : script_)
                if (ev.frame == frameNo_ && ev.kind == 3) saveScreenshot(ev.path, pw, ph);
        }
        SDL_GL_SwapWindow(window_);
        ++frameNo_;
    }
}

// --- Debug scripting ----------------------------------------------------------
// --step N            start the day at schedule step N (0=creator, 1=Music, 2=hallway...)
// --game NAME         jump into a Playground Game: dodgeball | tag | hide
// --click F:X:Y       click at virtual (X,Y) on frame F
// --hold F:ACTION:N   hold ACTION (up/down/left/right/sprint/interact/confirm) for N frames
// --shot F:PATH       save a screenshot (BMP) on frame F; the game quits after the last one
void Game::parseArgs(int argc, char** argv) {
    auto actionFrom = [](const std::string& s) {
        static const char* names[] = {"up", "down", "left", "right", "sprint", "interact", "pause", "confirm"};
        for (int i = 0; i < 8; ++i)
            if (s == names[i]) return i;
        return 0;
    };
    for (int i = 1; i + 1 < argc; ++i) {
        std::string a = argv[i], v = argv[i + 1];
        auto parts = [&]() {
            std::vector<std::string> out;
            size_t p = 0;
            int pieces = a == "--shot" ? 2 : 99;
            while ((int)out.size() < pieces - 1) {
                size_t c = v.find(':', p);
                if (c == std::string::npos) break;
                out.push_back(v.substr(p, c - p));
                p = c + 1;
            }
            out.push_back(v.substr(p));
            return out;
        }();
        if (a == "--log") { logPath_ = v; ++i; }
        else if (a == "--monkey") { monkeyFrames_ = std::stoi(v); scripted_ = true; ++i; }
        else if (a == "--step") { startStep_ = std::stoi(v); scripted_ = true; ++i; }
        else if (a == "--game") { startGame_ = v; scripted_ = true; ++i; }
        else if (a == "--click" && parts.size() == 3) {
            script_.push_back({std::stoi(parts[0]), 0, {std::stof(parts[1]), std::stof(parts[2])}, 0, true, ""});
            script_.push_back({std::stoi(parts[0]) + 1, 1, {}, 0, false, ""});
            scripted_ = true; ++i;
        } else if (a == "--hold" && parts.size() == 3) {
            int f = std::stoi(parts[0]), act = actionFrom(parts[1]), n = std::stoi(parts[2]);
            script_.push_back({f, 2, {}, act, true, ""});
            script_.push_back({f + n, 2, {}, act, false, ""});
            scripted_ = true; ++i;
        } else if (a == "--shot" && parts.size() == 2) {
            script_.push_back({std::stoi(parts[0]), 3, {}, 0, false, parts[1]});
            scripted_ = true; ++i;
        }
    }
}

void Game::runScript() {
    if (frameNo_ == 0) {
        audio.setMuted(true);
        if (save.look.name.empty()) save.look.name = "Quinn";
        if (startStep_ >= 0 || !startGame_.empty()) {
            day = DayState{};
            day.step = std::max(0, startStep_);
            if (!startGame_.empty()) day.step = 5;
            fade_ = Fade::None;
            scene_.reset();
            startStep();
            if (startGame_ == "dodgeball") { scene_.reset(); changeScene(makeDodgeballScene(*this)); }
            if (startGame_ == "tag") { scene_.reset(); changeScene(makeTagScene(*this)); }
            if (startGame_ == "hide") { scene_.reset(); changeScene(makeHideSeekScene(*this)); }
            fade_ = Fade::None;
        }
    }
    int lastShot = -1;
    for (auto& ev : script_) {
        if (ev.kind == 3) lastShot = std::max(lastShot, ev.frame);
        if (ev.frame != frameNo_) continue;
        if (ev.kind == 0) input.injectClick(ev.pos);
        if (ev.kind == 1) input.injectRelease();
        if (ev.kind == 2) input.injectAction((Action)ev.action, ev.down);
    }
    if (lastShot >= 0 && frameNo_ > lastShot) running_ = false;
    if (monkeyFrames_ > 0) {
        // Random input: clicks everywhere, wandering movement biased upward, frequent SPACE/Enter.
        if (frameNo_ % 7 == 0) input.injectClick({Rng::rangef(0, Renderer::W), Rng::rangef(0, Renderer::H)});
        if (frameNo_ % 7 == 1) input.injectRelease();
        if (frameNo_ % 25 == 0) {
            for (int a = 0; a < 5; ++a) input.injectAction((Action)a, false);
            input.injectAction(Rng::chance(0.5f) ? Action::Up : (Action)Rng::range(0, 3), true);
            if (Rng::chance(0.3f)) input.injectAction(Action::Sprint, true);
        }
        if (frameNo_ % 11 == 0) input.injectAction(Action::Interact, true);
        if (frameNo_ % 11 == 1) input.injectAction(Action::Interact, false);
        if (frameNo_ % 13 == 0) input.injectAction(Action::Confirm, true);
        if (frameNo_ % 13 == 1) input.injectAction(Action::Confirm, false);
        if (frameNo_ % 600 == 0) SDL_Log("monkey frame %d step %d", frameNo_, day.step);
        if (frameNo_ >= monkeyFrames_) running_ = false;
    }
}

void Game::saveScreenshot(const std::string& path, int pw, int ph) {
    std::vector<unsigned char> px((size_t)pw * ph * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    SDL_Surface* s = SDL_CreateSurface(pw, ph, SDL_PIXELFORMAT_ABGR8888);
    for (int y = 0; y < ph; ++y)
        std::memcpy((unsigned char*)s->pixels + (size_t)y * s->pitch, px.data() + (size_t)(ph - 1 - y) * pw * 4, (size_t)pw * 4);
    SDL_SaveBMP(s, path.c_str());
    SDL_DestroySurface(s);
}

void Game::frame(float dt) {
    time += dt;
    for (auto& t : toasts_) t.t += dt;

    // Pause menu toggle.
    if (input.pressed(Action::Pause) && fade_ == Fade::None && scene_ && scene_->pausable()) {
        paused_ = !paused_;
        audio.play(Sfx::Click);
    }

    bool sceneActive = fade_ == Fade::None && !paused_;
    if (scene_) {
        if (sceneActive) {
            // The always-visible sound button gets first claim on clicks in its corner.
            if (dist(input.mouse(), {1242, 38}) < 24 && input.mousePressed()) {
                audio.toggleMute();
                input.consumeClick();
            }
            scene_->update(dt);
        }
        uiActive = sceneActive;
        scene_->draw();
        uiActive = true;
    }

    // Transition handling.
    const float fadeTime = 0.35f;
    switch (fade_) {
        case Fade::None: break;
        case Fade::Out:
            fadeT_ += dt;
            if (fadeT_ >= fadeTime) {
                scene_ = std::move(next_);
                fadeT_ = 0;
                fade_ = cardTitle_.empty() ? Fade::In : Fade::Card;
            }
            break;
        case Fade::Card:
            fadeT_ += dt;
            if (fadeT_ >= 1.7f || (fadeT_ > 0.4f && (input.mousePressed() || input.pressed(Action::Confirm)))) {
                fadeT_ = 0;
                fade_ = Fade::In;
                input.consumeClick();
            }
            break;
        case Fade::In:
            fadeT_ += dt;
            if (fadeT_ >= fadeTime) fade_ = Fade::None;
            break;
    }
    drawOverlay();
}

void Game::drawOverlay() {
    // Toasts
    std::erase_if(toasts_, [](const Toast& t) { return t.t > 2.6f; });
    float y = 70;
    for (auto& t : toasts_) {
        float a = t.t < 0.2f ? t.t / 0.2f : t.t > 2.2f ? (2.6f - t.t) / 0.4f : 1.f;
        float w = fonts.bold.measure(t.text, 22) + 40;
        Rect box{Renderer::W / 2 - w / 2, y - (1 - a) * 20, w, 42};
        r.roundRect({box.x, box.y + 3, box.w, box.h}, 21, Pal::Shadow.withAlpha(0.2f * a));
        r.roundRect(box, 21, Pal::Paper.withAlpha(0.96f * a));
        fonts.bold.draw(r, t.text, {Renderer::W / 2, box.y + 7}, 22, t.color.withAlpha(a), Align::Center);
        y += 50;
    }

    // Sound toggle (top-right, always visible).
    Vec2 sc{1242, 38};
    r.circle({sc.x, sc.y + 2}, 22, Color(0, 0, 0, 0.25f));
    r.circle(sc, 22, Pal::Paper.withAlpha(0.92f));
    r.rect({sc.x - 11, sc.y - 5, 7, 10}, Pal::Ink);
    r.triangle({sc.x - 6, sc.y - 5}, {sc.x + 3, sc.y - 12}, {sc.x + 3, sc.y + 12}, Pal::Ink);
    r.triangle({sc.x - 6, sc.y - 5}, {sc.x + 3, sc.y + 12}, {sc.x - 6, sc.y + 5}, Pal::Ink);
    if (audio.muted()) {
        r.line({sc.x + 6, sc.y - 6}, {sc.x + 14, sc.y + 6}, 3, Pal::Red);
        r.line({sc.x + 14, sc.y - 6}, {sc.x + 6, sc.y + 6}, 3, Pal::Red);
    } else {
        r.arc({sc.x + 3, sc.y}, 8, 2.5f, -0.9f, 0.9f, Pal::Ink);
        r.arc({sc.x + 3, sc.y}, 13, 2.5f, -0.8f, 0.8f, Pal::Ink);
    }

    // Pause menu
    if (paused_) {
        r.rect({0, 0, Renderer::W, Renderer::H}, Color(0.1f, 0.06f, 0.15f, 0.55f));
        Rect p{440, 170, 400, 380};
        Ui::panel(*this, p);
        Ui::title(*this, "Paused", {640, 195}, 52, Pal::Ink);
        if (Ui::button(*this, {490, 285, 300, 64}, "Keep Playing", {Pal::Teal})) paused_ = false;
        if (Ui::button(*this, {490, 365, 300, 64}, audio.muted() ? "Sound: Off" : "Sound: On", {Pal::Purple}))
            audio.toggleMute();
        if (Ui::button(*this, {490, 445, 300, 64}, "Quit to Title", {Pal::Coral})) {
            paused_ = false;
            goToTitle();
        }
    }

    // Fade + title card
    float a = 0;
    if (fade_ == Fade::Out) a = fadeT_ / 0.35f;
    else if (fade_ == Fade::Card) a = 1;
    else if (fade_ == Fade::In) a = 1 - fadeT_ / 0.35f;
    if (a > 0) {
        r.rectGradient({0, 0, Renderer::W, Renderer::H}, Color::hex(0x5B3E8C, a), Color::hex(0x2E2350, a));
        if (fade_ == Fade::Card || (fade_ == Fade::In && !cardTitle_.empty())) {
            float t = fade_ == Fade::Card ? std::min(1.f, fadeT_ / 0.35f) : 1.f;
            float s = easeOutBack(t);
            for (int i = 0; i < 14; ++i) {
                float ang = i * 0.45f + time * 0.3f;
                r.star({640 + std::cos(ang) * (300 + i * 18), 360 + std::sin(ang) * (180 + i * 6)}, 8 + (i % 3) * 3, 3.5f,
                       Pal::Gold.withAlpha(0.5f * a));
            }
            Ui::title(*this, cardTitle_, {640, 290 - (1 - s) * 40}, 78, Pal::Paper.withAlpha(a));
            fonts.bold.draw(r, cardSub_, {640, 390}, 28, Pal::Gold.withAlpha(a * t), Align::Center);
        }
    }
}

void Game::changeScene(std::unique_ptr<Scene> s, const std::string& title, const std::string& sub) {
    if (!scene_) {
        scene_ = std::move(s);
        return;
    }
    next_ = std::move(s);
    cardTitle_ = title;
    cardSub_ = sub;
    fade_ = Fade::Out;
    fadeT_ = 0;
}

void Game::goToTitle() {
    audio.playMusic(Music::Title);
    changeScene(makeTitleScene(*this));
}

void Game::startNewGame() {
    save = SaveData{};
    save.look = Catalog::randomize({}, rng);
    save.look.name = "";
    beginDay();
}

void Game::continueGame() { beginDay(); }

void Game::beginDay() {
    day = DayState{};
    startStep();
}

void Game::finishStep() {
    day.step++;
    if (day.step >= (int)daySchedule().size()) day.step = 0;
    startStep();
}

void Game::startStep() {
    const ScheduleStep& s = daySchedule()[day.step];
    if (scripted_) log_.push_back("day " + std::to_string(save.dayNumber) + " step " + std::to_string(day.step) + " frame " + std::to_string(frameNo_));
    switch (s.kind) {
        case PeriodKind::Creator:
            audio.playMusic(Music::Title);
            changeScene(makeCreatorScene(*this), "Day " + std::to_string(save.dayNumber), "Time to get ready for school!");
            break;
        case PeriodKind::Class: {
            Subject sub = (Subject)s.index;
            audio.playMusic(Music::Classroom);
            std::string extra = day.pendingTardy ? "  (You're Tardy!)" : "";
            changeScene(makeClassScene(*this, sub), std::string(subjectName(sub)) + " Class",
                        "with " + Cast::teacher(sub).name + extra);
            break;
        }
        case PeriodKind::Hallway: {
            const ScheduleStep& nextStep = daySchedule()[day.step + 1];
            std::string dest = nextStep.kind == PeriodKind::Class ? std::string(subjectName((Subject)nextStep.index)) + " class"
                                                                  : "the cafeteria";
            audio.playMusic(Music::Hallway);
            changeScene(makeHallwayScene(*this, s.index), "Hallway Run!", "Get to " + dest + " before the bell!");
            break;
        }
        case PeriodKind::Recess:
            audio.playMusic(Music::Playground);
            changeScene(makeRecessScene(*this), "Recess!", "Walk up to a game to join in");
            break;
        case PeriodKind::Lunch:
            audio.playMusic(Music::Cafeteria);
            changeScene(makeLunchScene(*this), "Lunch Time", "Fill your tray, then find a seat");
            break;
        case PeriodKind::ReportCard:
            audio.playMusic(Music::Report);
            changeScene(makeReportCardScene(*this), "The Final Bell!", "Here's how your day went");
            break;
    }
}

void Game::finishDay() {
    ReportRecord rec;
    rec.day = save.dayNumber;
    rec.stars = totalStars(day);
    for (int i = 0; i < kSubjectCount; ++i) rec.grades[i] = day.correct[i] >= 0 ? letterGrade(day.correct[i]) : "-";
    save.reports.push_back(rec);
    save.starBank += rec.stars;
    save.dayNumber++;
    saveGame();
}

void Game::saveGame() {
    if (scripted_) return;  // scripted debug runs never touch the real save
    if (!SaveFile::write(save)) SDL_Log("Could not write save file: %s", SaveFile::path().c_str());
}

void Game::addFriendship(int id, int points, bool announce) {
    int before = save.friendship[id];
    save.friendship[id] = std::clamp(before + points, 0, kMaxFriendship);
    day.friendshipGained[id] += save.friendship[id] - before;
    if (announce && points > 0 && heartsFor(save.friendship[id]) > heartsFor(before)) {
        toast(Cast::classmate(id).name + " is a closer friend now!", Pal::Pink);
        audio.play(Sfx::Heart);
    }
}

void Game::toast(const std::string& text, Color c) {
    if (toasts_.size() >= 4) toasts_.erase(toasts_.begin());
    toasts_.push_back({text, c, 0.f});
}

bool Game::drawSprite(const std::string& name, const Rect& dst, Color tint) {
    auto it = sprites_.find(name);
    if (it == sprites_.end()) {
        Texture t;
        int w, h, n;
        std::string path = assetPath("sprites/" + name + ".png");
        if (unsigned char* px = stbi_load(path.c_str(), &w, &h, &n, 4)) {
            t = r.createTexture(w, h, px, true, true);
            stbi_image_free(px);
        }
        it = sprites_.emplace(name, t).first;
    }
    if (!it->second.valid()) return false;
    r.image(it->second, dst, tint);
    return true;
}
