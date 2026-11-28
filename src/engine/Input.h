#pragma once
// Input is read through game "actions" so that a touch layer (virtual joystick,
// on-screen buttons) can drive the same actions on iPad later.
#include "engine/Math.h"
#include <SDL3/SDL.h>
#include <string>

enum class Action { Up, Down, Left, Right, Sprint, Interact, Pause, Confirm, Count };

class Input {
public:
    void beginFrame();
    void handleEvent(const SDL_Event& e, Vec2 virtualMouse);
    void setMouse(Vec2 virtualMouse) { mouse_ = virtualMouse; }

    bool down(Action a) const { return down_[(int)a]; }
    bool pressed(Action a) const { return pressed_[(int)a]; }
    Vec2 moveVector() const;  // normalized WASD/arrow direction

    Vec2 mouse() const { return mouse_; }
    bool mousePressed() const { return mousePressed_; }  // left button went down this frame
    bool mouseReleased() const { return mouseReleased_; }
    bool mouseDown() const { return mouseDown_; }
    void consumeClick() { mousePressed_ = false; mouseReleased_ = false; }

    // Scripted input (debug/screenshot runs).
    void injectAction(Action a, bool isDown) {
        if (isDown && !down_[(int)a]) pressed_[(int)a] = true;
        down_[(int)a] = isDown;
    }
    void injectClick(Vec2 p) { mouse_ = p; mousePressed_ = true; mouseDown_ = true; }
    void injectRelease() { mouseReleased_ = true; mouseDown_ = false; }

    // Text entry (name box).
    const std::string& typedText() const { return typed_; }
    bool backspacePressed() const { return backspace_; }

private:
    bool down_[(int)Action::Count] = {};
    bool pressed_[(int)Action::Count] = {};
    Vec2 mouse_;
    bool mousePressed_ = false, mouseReleased_ = false, mouseDown_ = false;
    std::string typed_;
    bool backspace_ = false;
};
