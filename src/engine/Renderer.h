#pragma once
// 2D batched renderer. All game drawing goes through this interface so the
// OpenGL backend can be swapped (e.g. Metal / SDL_GPU on iPad) later.
// Coordinates are in a fixed virtual space of 1280x720, letterboxed to the window.
#include "engine/Math.h"
#include <string>
#include <vector>

struct Texture {
    unsigned id = 0;
    int w = 0, h = 0;
    bool valid() const { return id != 0; }
};

// Built-in tiling textures (generated at startup) for surfaces like grass and wood.
enum class Pattern {
    Noise,    // soft blotchy noise: grass, dirt, paper
    Grain,    // long streaks: wood planks
    Speckle,  // tiny dots: concrete, terrazzo, sand
    Count
};

class Renderer {
public:
    static constexpr float W = 1280.f;
    static constexpr float H = 720.f;

    bool init();
    void beginFrame(int pixelW, int pixelH, Color clear);
    void endFrame();

    // Window pixel position -> virtual coordinates.
    Vec2 toVirtual(Vec2 pixel) const;

    Texture createTexture(int w, int h, const unsigned char* rgba, bool smooth = true, bool mipmaps = false,
                          bool repeat = false);

    // Transform stack (translate then uniform scale), applied on the CPU.
    void pushTransform(Vec2 translate, float scale = 1.f);
    void popTransform();
    Vec2 transformPoint(Vec2 p) const;
    float currentScale() const { return xforms_.back().s; }

    // Clipping in virtual coordinates (not affected by transforms).
    void setClip(const Rect& r);
    void clearClip();

    // --- Outline layers ---------------------------------------------------
    // Everything drawn between beginOutline/endOutline is composited with a
    // soft dark outline around its silhouette (the cozy "sprite" look).
    // `bounds` (virtual coordinates, before transforms) must contain the drawing.
    // Layers don't nest: an inner begin/end pair just draws normally.
    void beginOutline(const Rect& bounds);
    void endOutline(Color outline, float thickness = 2.5f, Color tint = {1, 1, 1, 1});
    bool inOutline() const { return layerDepth_ > 0; }

    // --- Primitives -------------------------------------------------------
    void rect(const Rect& r, Color c);
    void rectGradient(const Rect& r, Color top, Color bottom);
    void rectGradientH(const Rect& r, Color left, Color right);
    void roundRect(const Rect& r, float radius, Color c);
    void roundRectGradient(const Rect& r, float radius, Color top, Color bottom);
    void roundRectOutline(const Rect& r, float radius, float thickness, Color c);
    void circle(Vec2 center, float radius, Color c, int segments = 0);
    void ellipse(Vec2 center, float rx, float ry, Color c, int segments = 0);
    // Ellipse fading from `inner` at the center to `outer` at the edge.
    void radial(Vec2 center, float rx, float ry, Color inner, Color outer, int segments = 0);
    // Soft contact shadow under feet and props.
    void softShadow(Vec2 center, float rx, float ry, float alpha = 0.28f);
    void ring(Vec2 center, float radius, float thickness, Color c, int segments = 0);
    void arc(Vec2 center, float radius, float thickness, float a0, float a1, Color c);
    void pie(Vec2 center, float radius, float a0, float a1, Color c);
    void triangle(Vec2 a, Vec2 b, Vec2 c, Color col);
    void triangle3(Vec2 a, Vec2 b, Vec2 c, Color ca, Color cb, Color cc);
    void quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color col);
    void line(Vec2 a, Vec2 b, float thickness, Color c);
    void polygon(const std::vector<Vec2>& convexPts, Color c);
    void star(Vec2 center, float outer, float inner, Color c, float rotation = 0.f);
    void heart(Vec2 center, float size, Color c);
    // Darkens the screen edges.
    void vignette(float strength = 0.35f, Color tint = {0.15f, 0.08f, 0.2f, 1});

    // --- Textures ---------------------------------------------------------
    void image(const Texture& t, const Rect& dst, Color tint = {1, 1, 1, 1});
    void imageUV(const Texture& t, const Rect& dst, const Rect& uv, Color tint = {1, 1, 1, 1});
    // Fills `dst` with a repeating pattern. `tileSize` is the size of one tile in
    // virtual pixels (x and y can differ to stretch it); `offset` scrolls it.
    void pattern(Pattern p, const Rect& dst, Vec2 tileSize, Color tint, Vec2 offset = {0, 0});

    int drawCallsLastFrame() const { return lastDrawCalls_; }

private:
    struct Vertex { float x, y, u, v, r, g, b, a; };
    struct Xform { Vec2 t; float s; };

    void setTexture(unsigned tex);
    void push(Vec2 p, Vec2 uv, Color c);
    void flush();
    int autoSegments(float radius) const;
    void ensureLayerTarget();
    void applyScissor();
    void createPatterns();

    unsigned program_ = 0, vao_ = 0, vbo_ = 0, white_ = 0;
    unsigned outlineProgram_ = 0;
    int uProj_ = -1, uOProj_ = -1, uOColor_ = -1, uORadius_ = -1;
    unsigned currentTex_ = 0;
    std::vector<Vertex> verts_;
    std::vector<Xform> xforms_{{{0, 0}, 1.f}};
    int pixelW_ = 1, pixelH_ = 1;
    float vpX_ = 0, vpY_ = 0, vpW_ = 1, vpH_ = 1;
    int drawCalls_ = 0, lastDrawCalls_ = 0;

    // Clip state, remembered so layers can restore it.
    bool clipOn_ = false;
    Rect clip_{};

    // Offscreen target for outline layers (supersampled 2x for smooth edges).
    unsigned fbo_ = 0, fboTex_ = 0;
    int fboW_ = 0, fboH_ = 0;
    int layerDepth_ = 0;
    Rect layerBounds_{};

    Texture patterns_[(int)Pattern::Count];
};
