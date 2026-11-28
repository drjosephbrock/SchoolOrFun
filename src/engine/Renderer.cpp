#include "engine/Renderer.h"
#include "engine/Gl.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdint>

namespace {
const char* kVS = R"(#version 330 core
layout(location=0) in vec2 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec4 aColor;
uniform mat4 uProj;
out vec2 vUV;
out vec4 vColor;
void main() {
    vUV = aUV;
    vColor = aColor;
    gl_Position = uProj * vec4(aPos, 0.0, 1.0);
})";

const char* kFS = R"(#version 330 core
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTex;
out vec4 FragColor;
void main() {
    FragColor = texture(uTex, vUV) * vColor;
})";

// Composites an offscreen layer (premultiplied alpha) with an outline around
// its silhouette. vColor is a premultiplied tint.
const char* kOutlineFS = R"(#version 330 core
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTex;
uniform vec4 uOutline;
uniform vec2 uRadius;
out vec4 FragColor;
void main() {
    vec4 c = texture(uTex, vUV);
    float a = 0.0;
    for (int i = 0; i < 16; ++i) {
        float ang = 6.2831853 * float(i) / 16.0;
        vec2 d = vec2(cos(ang), sin(ang));
        a = max(a, texture(uTex, vUV + d * uRadius).a);
        a = max(a, texture(uTex, vUV + d * uRadius * 0.5).a);
    }
    a = smoothstep(0.05, 0.6, a);
    vec4 o = vec4(uOutline.rgb, 1.0) * (a * uOutline.a);
    FragColor = (c + o * (1.0 - c.a)) * vColor;
})";

GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        SDL_Log("Shader compile error: %s", log);
    }
    return s;
}

GLuint link(const char* vsSrc, const char* fsSrc) {
    GLuint vs = compile(GL_VERTEX_SHADER, vsSrc), fs = compile(GL_FRAGMENT_SHADER, fsSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(p, sizeof log, nullptr, log);
        SDL_Log("Shader link error: %s", log);
        return 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return p;
}

constexpr size_t kMaxVerts = 60000;
const float kProj[16] = {2.f / Renderer::W, 0, 0, 0, 0, -2.f / Renderer::H, 0, 0, 0, 0, 1, 0, -1, 1, 0, 1};

// --- Pattern generation (tileable value noise) ---------------------------
uint32_t hash2(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
float lattice(int x, int y, int px, int py, uint32_t seed) {
    x = ((x % px) + px) % px;
    y = ((y % py) + py) % py;
    return (hash2(x, y, seed) & 0xFFFF) / 65535.f;
}
// Smooth periodic noise with `px` x `py` lattice cells across the texture.
float periodicNoise(float u, float v, int px, int py, uint32_t seed) {
    float x = u * px, y = v * py;
    int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
    float fx = x - x0, fy = y - y0;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = lattice(x0, y0, px, py, seed), b = lattice(x0 + 1, y0, px, py, seed);
    float c = lattice(x0, y0 + 1, px, py, seed), d = lattice(x0 + 1, y0 + 1, px, py, seed);
    return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}
}  // namespace

bool Renderer::init() {
    if (!loadGlFunctions()) return false;
    program_ = link(kVS, kFS);
    outlineProgram_ = link(kVS, kOutlineFS);
    if (!program_ || !outlineProgram_) return false;
    uProj_ = glGetUniformLocation(program_, "uProj");
    uOProj_ = glGetUniformLocation(outlineProgram_, "uProj");
    uOColor_ = glGetUniformLocation(outlineProgram_, "uOutline");
    uORadius_ = glGetUniformLocation(outlineProgram_, "uRadius");
    glUseProgram(outlineProgram_);
    glUniformMatrix4fv(uOProj_, 1, GL_FALSE, kProj);
    glUseProgram(program_);
    glUniformMatrix4fv(uProj_, 1, GL_FALSE, kProj);

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, kMaxVerts * sizeof(Vertex), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(4 * sizeof(float)));
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

    unsigned char whitePx[4] = {255, 255, 255, 255};
    white_ = createTexture(1, 1, whitePx, false).id;
    verts_.reserve(kMaxVerts);
    createPatterns();
    return true;
}

void Renderer::createPatterns() {
    const int N = 256;
    std::vector<unsigned char> px(N * N * 4, 255);
    auto build = [&](Pattern p, auto fn) {
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                float v = std::clamp(fn((x + 0.5f) / N, (y + 0.5f) / N, x, y), 0.f, 1.f);
                px[(y * N + x) * 4 + 3] = (unsigned char)(v * 255);
            }
        patterns_[(int)p] = createTexture(N, N, px.data(), true, true, true);
    };
    build(Pattern::Noise, [](float u, float v, int, int) {
        float n = periodicNoise(u, v, 4, 4, 1) * 0.5f + periodicNoise(u, v, 8, 8, 2) * 0.3f +
                  periodicNoise(u, v, 32, 32, 3) * 0.2f;
        return (n - 0.3f) * 2.2f;
    });
    build(Pattern::Grain, [](float u, float v, int, int) {
        // Streaks run along x: few cells across, many down.
        float n = periodicNoise(u, v, 2, 40, 4) * 0.55f + periodicNoise(u, v, 4, 90, 5) * 0.3f +
                  periodicNoise(u, v, 16, 16, 6) * 0.15f;
        return (n - 0.35f) * 2.4f;
    });
    build(Pattern::Speckle, [](float, float, int x, int y) {
        uint32_t h = hash2(x, y, 7);
        return (h & 0xFF) > 238 ? 0.5f + ((h >> 8) & 0xFF) / 510.f : 0.f;
    });
}

Texture Renderer::createTexture(int w, int h, const unsigned char* rgba, bool smooth, bool mipmaps, bool repeat) {
    flush();
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    GLint mag = smooth ? GL_LINEAR : GL_NEAREST;
    GLint min = mipmaps ? GL_LINEAR_MIPMAP_LINEAR : mag;
    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    if (mipmaps) glGenerateMipmap(GL_TEXTURE_2D);
    currentTex_ = 0;  // force rebind on next draw
    return {id, w, h};
}

void Renderer::beginFrame(int pixelW, int pixelH, Color clear) {
    pixelW_ = std::max(1, pixelW);
    pixelH_ = std::max(1, pixelH);
    float scale = std::min(pixelW_ / W, pixelH_ / H);
    vpW_ = W * scale;
    vpH_ = H * scale;
    vpX_ = (pixelW_ - vpW_) * 0.5f;
    vpY_ = (pixelH_ - vpH_) * 0.5f;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    clipOn_ = false;
    layerDepth_ = 0;
    glViewport(0, 0, pixelW_, pixelH_);
    glClearColor(0.08f, 0.07f, 0.12f, 1);  // letterbox bars
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport((GLint)vpX_, (GLint)(pixelH_ - vpY_ - vpH_), (GLsizei)vpW_, (GLsizei)vpH_);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program_);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    currentTex_ = 0;
    drawCalls_ = 0;
    xforms_.assign(1, {{0, 0}, 1.f});
    rect({0, 0, W, H}, clear);
}

void Renderer::endFrame() {
    while (layerDepth_ > 0) endOutline(Color(0, 0, 0, 0));
    flush();
    lastDrawCalls_ = drawCalls_;
}

Vec2 Renderer::toVirtual(Vec2 p) const {
    return {(p.x - vpX_) / vpW_ * W, (p.y - vpY_) / vpH_ * H};
}

void Renderer::pushTransform(Vec2 t, float s) {
    const Xform& cur = xforms_.back();
    xforms_.push_back({cur.t + t * cur.s, cur.s * s});
}
void Renderer::popTransform() {
    if (xforms_.size() > 1) xforms_.pop_back();
}
Vec2 Renderer::transformPoint(Vec2 p) const {
    const Xform& x = xforms_.back();
    return x.t + p * x.s;
}

void Renderer::applyScissor() {
    if (!clipOn_) {
        glDisable(GL_SCISSOR_TEST);
        return;
    }
    glEnable(GL_SCISSOR_TEST);
    float sx = vpX_ + clip_.x / W * vpW_;
    float sy = vpY_ + clip_.y / H * vpH_;
    float sw = clip_.w / W * vpW_, sh = clip_.h / H * vpH_;
    glScissor((GLint)sx, (GLint)(pixelH_ - sy - sh), (GLsizei)std::max(0.f, sw), (GLsizei)std::max(0.f, sh));
}

void Renderer::setClip(const Rect& r) {
    flush();
    clipOn_ = true;
    clip_ = r;
    if (layerDepth_ == 0) applyScissor();
}
void Renderer::clearClip() {
    flush();
    clipOn_ = false;
    if (layerDepth_ == 0) applyScissor();
}

// --- Outline layers --------------------------------------------------------

void Renderer::ensureLayerTarget() {
    int w = std::min(4096, (int)std::ceil(vpW_ * 2)), h = std::min(4096, (int)std::ceil(vpH_ * 2));
    w = std::max(w, 64);
    h = std::max(h, 36);
    if (fbo_ && w == fboW_ && h == fboH_) return;
    if (!fbo_) glGenFramebuffers(1, &fbo_);
    if (!fboTex_) glGenTextures(1, &fboTex_);
    glBindTexture(GL_TEXTURE_2D, fboTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) SDL_Log("Outline framebuffer incomplete");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    fboW_ = w;
    fboH_ = h;
    currentTex_ = 0;
}

void Renderer::beginOutline(const Rect& b) {
    if (layerDepth_++ > 0) return;
    flush();
    ensureLayerTarget();
    Vec2 a = transformPoint({b.x, b.y});
    float s = currentScale();
    layerBounds_ = {a.x, a.y, b.w * s, b.h * s};

    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, fboW_, fboH_);
    glEnable(GL_SCISSOR_TEST);
    float kx = fboW_ / W, ky = fboH_ / H;
    auto scissor = [&](float m) {
        Rect c{layerBounds_.x - m, layerBounds_.y - m, layerBounds_.w + 2 * m, layerBounds_.h + 2 * m};
        glScissor((GLint)std::floor(c.x * kx), (GLint)std::floor(fboH_ - (c.y + c.h) * ky),
                  (GLsizei)std::ceil(c.w * kx) + 1, (GLsizei)std::ceil(c.h * ky) + 1);
    };
    scissor(16);  // clear a margin so outline samples see empty space
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    scissor(8);
    // Build premultiplied colour in the layer.
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
}

void Renderer::endOutline(Color outline, float thickness, Color tint) {
    if (layerDepth_ == 0) return;
    if (--layerDepth_ > 0) return;
    flush();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport((GLint)vpX_, (GLint)(pixelH_ - vpY_ - vpH_), (GLsizei)vpW_, (GLsizei)vpH_);
    applyScissor();

    glUseProgram(outlineProgram_);
    glUniform4f(uOColor_, outline.r, outline.g, outline.b, outline.a);
    glUniform2f(uORadius_, thickness * currentScale() / W, thickness * currentScale() / H);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float m = 8;
    Rect d{layerBounds_.x - m, layerBounds_.y - m, layerBounds_.w + 2 * m, layerBounds_.h + 2 * m};
    Color pm{tint.r * tint.a, tint.g * tint.a, tint.b * tint.a, tint.a};
    xforms_.push_back({{0, 0}, 1.f});
    imageUV({fboTex_, fboW_, fboH_}, d, {d.x / W, 1 - d.y / H, d.w / W, -d.h / H}, pm);
    xforms_.pop_back();
    flush();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program_);
}

void Renderer::setTexture(unsigned tex) {
    if (tex != currentTex_) {
        flush();
        currentTex_ = tex;
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    if (verts_.size() + 6 * 64 >= kMaxVerts) flush();
}

void Renderer::push(Vec2 p, Vec2 uv, Color c) {
    Vec2 q = transformPoint(p);
    verts_.push_back({q.x, q.y, uv.x, uv.y, c.r, c.g, c.b, c.a});
}

void Renderer::flush() {
    if (verts_.empty()) return;
    glBufferSubData(GL_ARRAY_BUFFER, 0, verts_.size() * sizeof(Vertex), verts_.data());
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts_.size());
    verts_.clear();
    ++drawCalls_;
}

int Renderer::autoSegments(float radius) const {
    float s = radius * xforms_.back().s;
    return std::clamp((int)(s * 0.6f) + 10, 12, 64);
}

// --- Primitives ------------------------------------------------------------

void Renderer::triangle(Vec2 a, Vec2 b, Vec2 c, Color col) {
    setTexture(white_);
    push(a, {0, 0}, col);
    push(b, {0, 0}, col);
    push(c, {0, 0}, col);
}

void Renderer::triangle3(Vec2 a, Vec2 b, Vec2 c, Color ca, Color cb, Color cc) {
    setTexture(white_);
    push(a, {0, 0}, ca);
    push(b, {0, 0}, cb);
    push(c, {0, 0}, cc);
}

void Renderer::quad(Vec2 a, Vec2 b, Vec2 c, Vec2 d, Color col) {
    triangle(a, b, c, col);
    triangle(a, c, d, col);
}

void Renderer::rect(const Rect& r, Color c) {
    quad({r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h}, c);
}

void Renderer::rectGradient(const Rect& r, Color top, Color bottom) {
    Vec2 a{r.x, r.y}, b{r.x + r.w, r.y}, c{r.x + r.w, r.y + r.h}, d{r.x, r.y + r.h};
    triangle3(a, b, c, top, top, bottom);
    triangle3(a, c, d, top, bottom, bottom);
}

void Renderer::rectGradientH(const Rect& r, Color left, Color right) {
    Vec2 a{r.x, r.y}, b{r.x + r.w, r.y}, c{r.x + r.w, r.y + r.h}, d{r.x, r.y + r.h};
    triangle3(a, b, c, left, right, right);
    triangle3(a, c, d, left, right, left);
}

void Renderer::pie(Vec2 c, float radius, float a0, float a1, Color col) {
    int segs = std::max(3, (int)(autoSegments(radius) * std::abs(a1 - a0) / (2 * PI)) + 1);
    setTexture(white_);
    for (int i = 0; i < segs; ++i) {
        float t0 = a0 + (a1 - a0) * i / segs, t1 = a0 + (a1 - a0) * (i + 1) / segs;
        triangle(c, {c.x + std::cos(t0) * radius, c.y + std::sin(t0) * radius},
                 {c.x + std::cos(t1) * radius, c.y + std::sin(t1) * radius}, col);
    }
}

void Renderer::roundRect(const Rect& r, float radius, Color c) {
    radius = std::min({radius, r.w * 0.5f, r.h * 0.5f});
    if (radius <= 0.5f) { rect(r, c); return; }
    rect({r.x + radius, r.y, r.w - 2 * radius, r.h}, c);
    rect({r.x, r.y + radius, radius, r.h - 2 * radius}, c);
    rect({r.x + r.w - radius, r.y + radius, radius, r.h - 2 * radius}, c);
    pie({r.x + radius, r.y + radius}, radius, PI, 1.5f * PI, c);
    pie({r.x + r.w - radius, r.y + radius}, radius, 1.5f * PI, 2 * PI, c);
    pie({r.x + r.w - radius, r.y + r.h - radius}, radius, 0, 0.5f * PI, c);
    pie({r.x + radius, r.y + r.h - radius}, radius, 0.5f * PI, PI, c);
}

void Renderer::roundRectGradient(const Rect& r, float radius, Color top, Color bottom) {
    radius = std::max(0.5f, std::min({radius, r.w * 0.5f, r.h * 0.5f}));
    // The rounded rect as a convex polygon, fanned from the center.
    std::vector<Vec2> pts;
    int segs = std::max(3, autoSegments(radius) / 4);
    Vec2 centers[4] = {{r.x + r.w - radius, r.y + r.h - radius}, {r.x + radius, r.y + r.h - radius},
                       {r.x + radius, r.y + radius}, {r.x + r.w - radius, r.y + radius}};
    for (int k = 0; k < 4; ++k)
        for (int i = 0; i <= segs; ++i) {
            float a = (k + (float)i / segs) * 0.5f * PI;
            pts.push_back(centers[k] + Vec2{std::cos(a), std::sin(a)} * radius);
        }
    auto col = [&](Vec2 p) {
        float t = clampf((p.y - r.y) / std::max(1.f, r.h), 0, 1);
        return lerpc(top, bottom, t);
    };
    Vec2 c{r.x + r.w / 2, r.y + r.h / 2};
    Color cc = col(c);
    for (size_t i = 0; i < pts.size(); ++i) {
        Vec2 a = pts[i], b = pts[(i + 1) % pts.size()];
        triangle3(c, a, b, cc, col(a), col(b));
    }
}

void Renderer::roundRectOutline(const Rect& r, float radius, float t, Color c) {
    radius = std::min({radius, r.w * 0.5f, r.h * 0.5f});
    rect({r.x + radius, r.y, r.w - 2 * radius, t}, c);
    rect({r.x + radius, r.y + r.h - t, r.w - 2 * radius, t}, c);
    rect({r.x, r.y + radius, t, r.h - 2 * radius}, c);
    rect({r.x + r.w - t, r.y + radius, t, r.h - 2 * radius}, c);
    float rr = radius - t * 0.5f;
    arc({r.x + radius, r.y + radius}, rr, t, PI, 1.5f * PI, c);
    arc({r.x + r.w - radius, r.y + radius}, rr, t, 1.5f * PI, 2 * PI, c);
    arc({r.x + r.w - radius, r.y + r.h - radius}, rr, t, 0, 0.5f * PI, c);
    arc({r.x + radius, r.y + r.h - radius}, rr, t, 0.5f * PI, PI, c);
}

void Renderer::ellipse(Vec2 c, float rx, float ry, Color col, int segments) {
    int segs = segments > 0 ? segments : autoSegments(std::max(rx, ry));
    for (int i = 0; i < segs; ++i) {
        float t0 = 2 * PI * i / segs, t1 = 2 * PI * (i + 1) / segs;
        triangle(c, {c.x + std::cos(t0) * rx, c.y + std::sin(t0) * ry},
                 {c.x + std::cos(t1) * rx, c.y + std::sin(t1) * ry}, col);
    }
}

void Renderer::radial(Vec2 c, float rx, float ry, Color inner, Color outer, int segments) {
    int segs = segments > 0 ? segments : autoSegments(std::max(rx, ry));
    for (int i = 0; i < segs; ++i) {
        float t0 = 2 * PI * i / segs, t1 = 2 * PI * (i + 1) / segs;
        triangle3(c, {c.x + std::cos(t0) * rx, c.y + std::sin(t0) * ry},
                  {c.x + std::cos(t1) * rx, c.y + std::sin(t1) * ry}, inner, outer, outer);
    }
}

void Renderer::softShadow(Vec2 c, float rx, float ry, float alpha) {
    const float r0 = 0.16f, g0 = 0.09f, b0 = 0.18f;
    radial(c, rx * 1.25f, ry * 1.25f, Color(r0, g0, b0, alpha * 0.6f), Color(r0, g0, b0, 0));
    radial(c, rx * 0.85f, ry * 0.85f, Color(r0, g0, b0, alpha), Color(r0, g0, b0, alpha * 0.25f));
}

void Renderer::vignette(float s, Color t) {
    Color edge(t.r, t.g, t.b, s), none(t.r, t.g, t.b, 0);
    rectGradient({0, 0, W, 140}, edge, none);
    rectGradient({0, H - 170, W, 170}, none, edge);
    rectGradientH({0, 0, 220, H}, edge, none);
    rectGradientH({W - 220, 0, 220, H}, none, edge);
}

void Renderer::circle(Vec2 c, float radius, Color col, int segments) { ellipse(c, radius, radius, col, segments); }

void Renderer::arc(Vec2 c, float radius, float t, float a0, float a1, Color col) {
    int segs = std::max(3, (int)(autoSegments(radius) * std::abs(a1 - a0) / (2 * PI)) + 1);
    float ri = radius - t * 0.5f, ro = radius + t * 0.5f;
    for (int i = 0; i < segs; ++i) {
        float t0 = a0 + (a1 - a0) * i / segs, t1 = a0 + (a1 - a0) * (i + 1) / segs;
        Vec2 d0{std::cos(t0), std::sin(t0)}, d1{std::cos(t1), std::sin(t1)};
        quad(c + d0 * ri, c + d0 * ro, c + d1 * ro, c + d1 * ri, col);
    }
}

void Renderer::ring(Vec2 c, float radius, float t, Color col, int segments) {
    (void)segments;
    arc(c, radius, t, 0, 2 * PI, col);
}

void Renderer::line(Vec2 a, Vec2 b, float t, Color c) {
    Vec2 d = (b - a).normalized();
    Vec2 n{-d.y * t * 0.5f, d.x * t * 0.5f};
    quad(a + n, b + n, b - n, a - n, c);
}

void Renderer::polygon(const std::vector<Vec2>& pts, Color c) {
    for (size_t i = 1; i + 1 < pts.size(); ++i) triangle(pts[0], pts[i], pts[i + 1], c);
}

void Renderer::star(Vec2 c, float outer, float inner, Color col, float rot) {
    for (int i = 0; i < 10; ++i) {
        float a0 = rot - PI / 2 + i * PI / 5, a1 = rot - PI / 2 + (i + 1) * PI / 5;
        float r0 = (i % 2 == 0) ? outer : inner, r1 = (i % 2 == 0) ? inner : outer;
        triangle(c, {c.x + std::cos(a0) * r0, c.y + std::sin(a0) * r0},
                 {c.x + std::cos(a1) * r1, c.y + std::sin(a1) * r1}, col);
    }
}

void Renderer::heart(Vec2 c, float s, Color col) {
    float r = s * 0.3f;
    circle({c.x - r * 0.95f, c.y - r * 0.4f}, r, col);
    circle({c.x + r * 0.95f, c.y - r * 0.4f}, r, col);
    triangle({c.x - r * 1.9f, c.y - r * 0.15f}, {c.x + r * 1.9f, c.y - r * 0.15f}, {c.x, c.y + s * 0.55f}, col);
}

void Renderer::image(const Texture& t, const Rect& dst, Color tint) { imageUV(t, dst, {0, 0, 1, 1}, tint); }

void Renderer::imageUV(const Texture& t, const Rect& d, const Rect& uv, Color tint) {
    setTexture(t.id);
    push({d.x, d.y}, {uv.x, uv.y}, tint);
    push({d.x + d.w, d.y}, {uv.x + uv.w, uv.y}, tint);
    push({d.x + d.w, d.y + d.h}, {uv.x + uv.w, uv.y + uv.h}, tint);
    push({d.x, d.y}, {uv.x, uv.y}, tint);
    push({d.x + d.w, d.y + d.h}, {uv.x + uv.w, uv.y + uv.h}, tint);
    push({d.x, d.y + d.h}, {uv.x, uv.y + uv.h}, tint);
}

void Renderer::pattern(Pattern p, const Rect& d, Vec2 tile, Color tint, Vec2 off) {
    const Texture& t = patterns_[(int)p];
    if (!t.valid()) return;
    imageUV(t, d, {(d.x - off.x) / tile.x, (d.y - off.y) / tile.y, d.w / tile.x, d.h / tile.y}, tint);
}
