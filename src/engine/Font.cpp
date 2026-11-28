#include "engine/Font.h"
#include <SDL3/SDL.h>
#include <stb/stb_truetype.h>
#include <fstream>
#include <iterator>

uint32_t nextCodepoint(const std::string& s, size_t& i) {
    unsigned char c = (unsigned char)s[i++];
    if (c < 0x80) return c;
    int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    uint32_t cp = c & (0x3F >> extra);
    for (int k = 0; k < extra && i < s.size(); ++k) cp = (cp << 6) | ((unsigned char)s[i++] & 0x3F);
    return cp;
}

bool Font::load(Renderer& r, const std::string& path, float bakePx) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { SDL_Log("Font not found: %s", path.c_str()); return false; }
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());

    bakePx_ = bakePx;
    const int AW = 1024, AH = 1024;
    std::vector<unsigned char> alpha(AW * AH, 0);
    std::vector<stbtt_packedchar> packed(224);
    stbtt_pack_context pc;
    if (!stbtt_PackBegin(&pc, alpha.data(), AW, AH, 0, 2, nullptr)) return false;
    stbtt_PackSetOversampling(&pc, 1, 1);
    if (!stbtt_PackFontRange(&pc, data.data(), 0, bakePx, 32, 224, packed.data())) {
        SDL_Log("Font atlas too small for %s", path.c_str());
    }
    stbtt_PackEnd(&pc);

    stbtt_fontinfo info;
    stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0));
    int asc, desc, gap;
    stbtt_GetFontVMetrics(&info, &asc, &desc, &gap);
    ascent_ = asc * stbtt_ScaleForPixelHeight(&info, bakePx);

    glyphs_.resize(224);
    for (int i = 0; i < 224; ++i) {
        const stbtt_packedchar& p = packed[i];
        glyphs_[i] = {p.xoff, p.yoff, p.xoff2, p.yoff2,
                      p.x0 / (float)AW, p.y0 / (float)AH, p.x1 / (float)AW, p.y1 / (float)AH, p.xadvance};
    }

    std::vector<unsigned char> rgba(AW * AH * 4);
    for (int i = 0; i < AW * AH; ++i) {
        rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = alpha[i];
    }
    tex_ = r.createTexture(AW, AH, rgba.data(), true, true);
    return true;
}

const Font::Glyph* Font::glyph(uint32_t cp) const {
    if (glyphs_.empty()) return nullptr;
    if (cp == 0x2019 || cp == 0x2018) cp = '\'';
    if (cp == 0x201C || cp == 0x201D) cp = '"';
    if (cp == 0x2014 || cp == 0x2013) cp = '-';
    if (cp < 32 || cp >= 256) cp = '?';
    return &glyphs_[cp - 32];
}

float Font::measure(const std::string& text, float size) const {
    float s = size / bakePx_, w = 0;
    for (size_t i = 0; i < text.size();) {
        const Glyph* g = glyph(nextCodepoint(text, i));
        if (g) w += g->advance * s;
    }
    return w;
}

void Font::draw(Renderer& r, const std::string& text, Vec2 pos, float size, Color c, Align align) const {
    if (!loaded()) return;
    float s = size / bakePx_;
    float x = pos.x;
    if (align != Align::Left) {
        float w = measure(text, size);
        x -= (align == Align::Center) ? w * 0.5f : w;
    }
    float baseline = pos.y + ascent_ * s + (lineHeight(size) - size) * 0.5f;
    for (size_t i = 0; i < text.size();) {
        const Glyph* g = glyph(nextCodepoint(text, i));
        if (!g) continue;
        if (g->x1 > g->x0) {
            r.imageUV(tex_, {x + g->x0 * s, baseline + g->y0 * s, (g->x1 - g->x0) * s, (g->y1 - g->y0) * s},
                      {g->u0, g->v0, g->u1 - g->u0, g->v1 - g->v0}, c);
        }
        x += g->advance * s;
    }
}

std::vector<std::string> Font::wrap(const std::string& text, float size, float maxWidth) const {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t nl = text.find('\n', start);
        std::string para = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        std::string line;
        size_t p = 0;
        while (p < para.size()) {
            size_t sp = para.find(' ', p);
            std::string word = para.substr(p, sp == std::string::npos ? std::string::npos : sp - p);
            std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && measure(candidate, size) > maxWidth) {
                lines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
            if (sp == std::string::npos) break;
            p = sp + 1;
        }
        lines.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return lines;
}

float Font::drawWrapped(Renderer& r, const std::string& text, Vec2 pos, float size, float maxWidth, Color c,
                        Align align) const {
    auto lines = wrap(text, size, maxWidth);
    float y = pos.y;
    for (auto& l : lines) {
        float x = pos.x;
        if (align == Align::Center) x += maxWidth * 0.5f;
        if (align == Align::Right) x += maxWidth;
        draw(r, l, {x, y}, size, c, align);
        y += lineHeight(size);
    }
    return y - pos.y;
}
