#pragma once
// Shared pieces for Recess: the playground backdrop, a walking controller and
// the end-of-game results panel.
#include "game/CharacterArt.h"
#include "game/Game.h"
#include "game/Scenery.h"

struct Walker2D {
    Vec2 pos;
    Vec2 vel;
    Facing facing = Facing::Down;
    float phase = 0;
    bool moving = false;

    // Moves toward `dir * speed` with smoothing, clamped to bounds.
    void step(Vec2 dir, float speed, const Rect& bounds, float dt, float accel = 14.f);
    Pose pose(float time) const { return {facing, phase, moving, time}; }
};

namespace Playground {
void drawBackdrop(Game& g, bool withEquipment);
// Draws the results panel; returns true when the player clicks to go back to class.
bool resultsPanel(Game& g, const std::string& title, const std::string& line, int stars);
// Records the Playground Game result and moves on to the next Period.
void finishRecess(Game& g, const std::string& game, int stars);
}  // namespace Playground
