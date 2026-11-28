#include "engine/Input.h"

namespace {
int actionFor(SDL_Keycode k) {
    switch (k) {
        case SDLK_W: case SDLK_UP: return (int)Action::Up;
        case SDLK_S: case SDLK_DOWN: return (int)Action::Down;
        case SDLK_A: case SDLK_LEFT: return (int)Action::Left;
        case SDLK_D: case SDLK_RIGHT: return (int)Action::Right;
        case SDLK_LSHIFT: case SDLK_RSHIFT: return (int)Action::Sprint;
        case SDLK_SPACE: case SDLK_E: return (int)Action::Interact;
        case SDLK_ESCAPE: return (int)Action::Pause;
        case SDLK_RETURN: case SDLK_KP_ENTER: return (int)Action::Confirm;
        default: return -1;
    }
}
}  // namespace

void Input::beginFrame() {
    for (bool& p : pressed_) p = false;
    mousePressed_ = mouseReleased_ = false;
    typed_.clear();
    backspace_ = false;
}

void Input::handleEvent(const SDL_Event& e, Vec2 vm) {
    switch (e.type) {
        case SDL_EVENT_KEY_DOWN: {
            if (e.key.key == SDLK_BACKSPACE) backspace_ = true;
            int a = actionFor(e.key.key);
            if (a >= 0) {
                if (!down_[a] && !e.key.repeat) pressed_[a] = true;
                down_[a] = true;
            }
            break;
        }
        case SDL_EVENT_KEY_UP: {
            int a = actionFor(e.key.key);
            if (a >= 0) down_[a] = false;
            break;
        }
        case SDL_EVENT_TEXT_INPUT: typed_ += e.text.text; break;
        case SDL_EVENT_MOUSE_MOTION: mouse_ = vm; break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            mouse_ = vm;
            if (e.button.button == SDL_BUTTON_LEFT) { mousePressed_ = true; mouseDown_ = true; }
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            mouse_ = vm;
            if (e.button.button == SDL_BUTTON_LEFT) { mouseReleased_ = true; mouseDown_ = false; }
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            for (bool& d : down_) d = false;
            mouseDown_ = false;
            break;
        default: break;
    }
}

Vec2 Input::moveVector() const {
    Vec2 v{0, 0};
    if (down(Action::Up)) v.y -= 1;
    if (down(Action::Down)) v.y += 1;
    if (down(Action::Left)) v.x -= 1;
    if (down(Action::Right)) v.x += 1;
    return v.normalized();
}
