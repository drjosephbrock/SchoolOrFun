#pragma once
// Code-drawn chibi characters in a 3/4 top-down style.
#include "engine/Renderer.h"
#include "game/Appearance.h"

enum class Facing { Down, Up, Left, Right };

// Facial expression.
enum class Mood { Content, Happy, Worried, Surprised };

struct Pose {
    Facing facing = Facing::Down;
    float walkPhase = 0.f;  // advances while walking; 0 = standing
    bool walking = false;
    float time = 0.f;       // global time, for sparkles and blinking
    float squash = 0.f;     // >0 briefly squashes (bumps, hits)
    bool seated = false;    // sitting at a desk (legs hidden)
    Mood mood = Mood::Content;
    float lift = 0.f;       // height above the ground (jumping); the shadow stays put
};

// Draws a character whose feet are at `feet`. Base height is ~96px at scale 1.
void drawCharacter(Renderer& r, const Appearance& a, Vec2 feet, const Pose& pose, float scale = 1.f);

// Facing from a movement vector (keeps `current` if not moving).
Facing facingFrom(Vec2 move, Facing current);
