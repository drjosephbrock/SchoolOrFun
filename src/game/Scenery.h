#pragma once
// Reusable code-drawn props and backdrops.
#include "engine/Renderer.h"
#include <functional>
#include <vector>

namespace Scenery {
// Outline colour used for props, matching the characters' outline.
const Color kOutline = Color::hex(0x3A2436, 0.85f);

// Deterministic "random" in [0,1) for placing details that must not flicker.
float hash01(int i, int salt = 0);

void sky(Renderer& r, const Rect& area, float time);
void cloud(Renderer& r, Vec2 c, float s);
void tree(Renderer& r, Vec2 base, float s, float time);
void bush(Renderer& r, Vec2 c, float s, float shake = 0.f);
void grass(Renderer& r, const Rect& area, float time);
void schoolBuilding(Renderer& r, Vec2 baseCenter, float s);
void locker(Renderer& r, const Rect& rc, Color c, float openAmount = 0.f);
void desk(Renderer& r, Vec2 c, float s, int variant = 0);
// A school chair seen from behind, drawn over a seated kid (feet at `feet`).
void chairBack(Renderer& r, Vec2 feet, float s, Color c);
void table(Renderer& r, const Rect& rc);
void flower(Renderer& r, Vec2 c, Color petal, float s);

// --- Building blocks ---------------------------------------------------
void brickWall(Renderer& r, const Rect& area, Color brick, float brickH = 18.f);
void woodFloor(Renderer& r, const Rect& area, Color wood, float plankH = 38.f);
void tileFloor(Renderer& r, const Rect& area, Color a, Color b, float tile, Vec2 origin = {0, 0});
void window(Renderer& r, const Rect& glass, float time, Color curtain, bool curtains = true);
// Soft diagonal light shafts falling from `from` (a window) to `to` (a floor area).
void sunbeams(Renderer& r, const Rect& from, const Rect& to, float time, float strength = 0.12f);
void pottedPlant(Renderer& r, Vec2 base, float s, float time);
void rug(Renderer& r, const Rect& rc, Color main, Color border);
void corkBoard(Renderer& r, const Rect& rc);
void dirt(Renderer& r, const Rect& rc, float radius = 18.f);

// Playground props. `base` is where the prop meets the ground.
void slide(Renderer& r, Vec2 base);
void shed(Renderer& r, Vec2 base);
void tunnel(Renderer& r, Vec2 base);
void picnicTable(Renderer& r, Vec2 base);
void rock(Renderer& r, Vec2 base);
void sandbox(Renderer& r, const Rect& rc);
void cone(Renderer& r, Vec2 base);
void ball(Renderer& r, Vec2 c, float radius, Color col);
// Playground: grass with the school wall along the top.
void playground(Renderer& r, float time);

// Cafeteria walls and floor (floor starts at y = 200).
void cafeteria(Renderer& r, float time);

// Full classroom backdrop (walls, floor, rug, window, decor). `wall` tints the walls.
void classroom(Renderer& r, float time, Color wall);
}  // namespace Scenery

// Collects draw calls and runs them sorted by y, so characters and props
// overlap correctly in the 3/4 view.
class DepthList {
public:
    void add(float y, std::function<void()> fn) { items_.push_back({y, (int)items_.size(), std::move(fn)}); }
    void flush();

private:
    struct Item { float y; int order; std::function<void()> fn; };
    std::vector<Item> items_;
};
