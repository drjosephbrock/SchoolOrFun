#pragma once
#include "engine/Renderer.h"
#include <string>
#include <vector>

enum class Align { Left, Center, Right };

// TrueType font baked into a texture atlas (via stb_truetype) and drawn at any size.
class Font {
public:
    bool load(Renderer& r, const std::string& path, float bakePx = 64.f);
    bool loaded() const { return tex_.valid(); }

    float measure(const std::string& text, float size) const;
    float lineHeight(float size) const { return size * 1.25f; }

    // Draws one line; pos.y is the top of the line box.
    void draw(Renderer& r, const std::string& text, Vec2 pos, float size, Color c, Align align = Align::Left) const;

    // Word-wraps into lines no wider than maxWidth.
    std::vector<std::string> wrap(const std::string& text, float size, float maxWidth) const;
    // Draws wrapped text starting at pos (top). Returns total height used.
    float drawWrapped(Renderer& r, const std::string& text, Vec2 pos, float size, float maxWidth, Color c,
                      Align align = Align::Left) const;

private:
    struct Glyph { float x0, y0, x1, y1; float u0, v0, u1, v1; float advance; };
    const Glyph* glyph(uint32_t cp) const;

    Texture tex_;
    float bakePx_ = 64.f;
    float ascent_ = 0.f;
    std::vector<Glyph> glyphs_;  // codepoints 32..255
};

// UTF-8 decode helper. Advances i; returns codepoint.
uint32_t nextCodepoint(const std::string& s, size_t& i);

struct Fonts {
    Font display;  // rounded headline font
    Font body;     // very readable body text
    Font bold;
};
