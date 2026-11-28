#pragma once
// Immediate-mode UI widgets shared by all scenes.
#include "game/Game.h"

namespace Pal {
const Color Ink = Color::hex(0x3B2F4A);
const Color InkSoft = Color::hex(0x6B5E7B);
const Color Cream = Color::hex(0xFFF8EC);
const Color Paper = Color::hex(0xFFFDF7);
const Color Coral = Color::hex(0xFF7A59);
const Color Teal = Color::hex(0x2FB5A0);
const Color Purple = Color::hex(0x8E6BDB);
const Color Gold = Color::hex(0xFFC93C);
const Color Sky = Color::hex(0x6CC4F2);
const Color Pink = Color::hex(0xF486B8);
const Color Green = Color::hex(0x5BBE6A);
const Color Red = Color::hex(0xE5484D);
const Color Shadow = Color(0.1f, 0.05f, 0.15f, 0.22f);
}  // namespace Pal

namespace Ui {
struct ButtonStyle {
    Color fill = Pal::Coral;
    Color text = Pal::Paper;
    float textSize = 26.f;
    float radius = 16.f;
    bool plain = false;  // use the highly readable body font (for sentences)
};

// Draws a button; returns true when clicked this frame.
bool button(Game& g, const Rect& r, const std::string& label, const ButtonStyle& st = {}, bool enabled = true);
bool hovered(Game& g, const Rect& r);
void panel(Game& g, const Rect& r, Color fill = Pal::Cream, float radius = 20.f);
void stars(Game& g, Vec2 center, int filled, int max = 3, float size = 22.f);
void hearts(Game& g, Vec2 left, int points, float size = 16.f);
void meter(Game& g, const Rect& r, float fraction, Color fill, Color back = Color(0, 0, 0, 0.15f));
// Text with a soft drop shadow.
void title(Game& g, const std::string& text, Vec2 pos, float size, Color c = Pal::Paper, Align a = Align::Center);
// Small round icon button (e.g. sound toggle); returns clicked.
bool iconButton(Game& g, Vec2 center, float radius, Color fill);
// "Press SPACE" style prompt bubble above a world position.
void prompt(Game& g, Vec2 pos, const std::string& text);
// Speech bubble with wrapped text.
void bubble(Game& g, Vec2 tail, const std::string& text, float maxWidth = 260.f);
}  // namespace Ui
