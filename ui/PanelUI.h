// PanelUI.h - the pedal face. The panel is a picture (ui/gen_art.py); everything that moves is drawn here.
// The layout follows PedalDef::controls, so a new pedal gets its knobs and switches without any UI code.
#pragma once
#include "NanoVG.hpp"
#include "Assets.h"
#include "../dsp/Params.h"
#include <cctype>
USE_NAMESPACE_DGL

struct PanelHost { virtual ~PanelHost() {} virtual void uiBegin(int) = 0; virtual void uiSet(int, float) = 0; virtual void uiEnd(int) = 0; };

struct PanelUI {
    static constexpr float W = 580, H = 840;
    PanelHost& host; float v[pCount]; double now = 0; bool fine = false; int drag = -1;
    explicit PanelUI(PanelHost& h) : host(h) { for (int i = 0; i < pCount; i++) v[i] = kParams[i].def; }

    // ---------------------------------------------------------------- layout
    // Knobs sit above the coat of arms, in one row or two; switches are small footswitches beside the main one.
    struct Item { int param; const char* label; float x, y, r; bool sw; const std::vector<const char*>* steps; };
    int knobs() const { int n = 0; for (const Control& c : kPedals[pedalIndex(v[pModel])]->controls) n += c.slot < Switch1; return n; }
    std::vector<Item> items() const {
        std::vector<Item> out; const auto& c = kPedals[pedalIndex(v[pModel])]->controls; const int n = knobs(), top = n <= 4 ? n : (n + 1) / 2; int i = 0;
        for (const Control& q : c) {
            if (q.slot >= Switch1) { out.push_back({pSwitch1 + q.slot - Switch1, q.label, q.slot == Switch1 ? 124.f : W - 124, footY, 32, true, nullptr}); continue; }
            const bool first = i < top; const int row = first ? top : n - top, k = first ? i : i - top; const float r = n <= 3 ? 55 : 47, gap = n <= 3 ? 172 : row == 4 ? 129 : 160;
            out.push_back({pKnob + q.slot, q.label, W / 2 + (k - (row - 1) * .5f) * gap, n > 4 ? (first ? 232.f : 604.f) : 240.f, r, false, q.steps.empty() ? nullptr : &q.steps}); i++; }
        return out;
    }
    static constexpr float bx = 100, by = 106, bw = W - 200, bh = 42, footX = W / 2, footY = 758, footR = 39, lampY = 702;
    float rowH() const { return std::min(44.f, (H - 40 - by - bh) / kNumPedals); }

    // ---------------------------------------------------------------- input (window pixels)
    void mouse(bool press, double px, double py) {
        point(px, py);
        if (!press) { if (drag >= 0) { host.uiEnd(drag); drag = -1; } return; }
        if (open) { const int k = rowAt(); open = false; if (k >= 0) once(pModel, (float)k); return; }
        if (inBox()) { open = true; return; }
        if (std::hypot(mx - footX, my - footY) < footR) { once(pBypass, v[pBypass] > .5f ? 0 : 1); return; }
        for (const Item& i : items()) if (hit(i)) {
            if (i.sw) { once(i.param, v[i.param] > .5f ? 0 : 1); return; }
            if (lastHit == i.param && now - lastTime < .35) { once(i.param, kParams[i.param].def); lastHit = -1; return; }   // double-click resets
            lastHit = i.param; lastTime = now; drag = i.param; dragValue = v[drag]; dragY = my; dragX = mx; host.uiBegin(drag); return; }
        lastHit = -1;
    }
    void motion(double px, double py) {
        point(px, py); if (drag < 0) return;
        const float span = kParams[drag].max - kParams[drag].min; dragValue += ((dragY - my) + (mx - dragX) * .5f) / (fine ? 1400 : 210) * span; dragY = my; dragX = mx;
        dragValue = clamp(drag, dragValue); set(drag, dragValue);
    }
    void wheel(double px, double py, double d) {
        point(px, py); if (open || drag >= 0) return;
        for (const Item& i : items()) if (!i.sw && hit(i)) { const float span = kParams[i.param].max - kParams[i.param].min; once(i.param, clamp(i.param, v[i.param] + (float)(d > 0 ? 1 : -1) * span * (fine ? .005f : .025f))); touched = i.param; touchTime = now; return; }
    }
    bool key(int k) { if (open && k == 27) { open = false; return true; } return false; }

    // ---------------------------------------------------------------- drawing
    void draw(NanoVG& g, float w, float h, double t) {
        now = t; if (!g.getContext()) return;
        if (!ready) { g.createFontFromMemory("ui", kFontTtf, sizeof kFontTtf, false); panel = g.createImageFromMemory(kPanelPng, sizeof kPanelPng, NanoVG::IMAGE_GENERATE_MIPMAPS); crest = g.createImageFromMemory(kCrestPng, sizeof kCrestPng, NanoVG::IMAGE_GENERATE_MIPMAPS);
            knob = g.createImageFromMemory(kKnobPng, sizeof kKnobPng, NanoVG::IMAGE_GENERATE_MIPMAPS); foot = g.createImageFromMemory(kFootPng, sizeof kFootPng, NanoVG::IMAGE_GENERATE_MIPMAPS); ready = true; }
        sc = std::min(w / W, h / H); ox = (w - W * sc) / 2; oy = (h - H * sc) / 2;
        g.beginPath(); g.rect(0, 0, w, h); g.fillColor(Color(0, 0, 0)); g.fill();
        g.save(); g.translate(ox, oy); g.scale(sc, sc); g.fontFace("ui");
        image(g, panel, 0, 0, W, H);
        const PedalDef& p = *kPedals[pedalIndex(v[pModel])]; const bool on = v[pBypass] < .5f;
        { const bool two = knobs() > 4; const float w2 = two ? 424 : 536, h2 = w2 * 850 / 1670, y2 = two ? 324 : 372; image(g, crest, W / 2 - w2 / 2, y2, w2, h2, on ? 1 : .72f); }
        for (const Item& i : items()) i.sw ? drawSwitch(g, i, on) : drawKnob(g, i);
        lamp(g, footX, lampY, on, 1); image(g, foot, footX - footR * 1.12f, footY - footR * 1.12f, footR * 2.24f, footR * 2.24f);
        text(g, on ? "On" : "Bypassed", footX, 812, 19, on ? cream : dim, .3f);
        // drop-down
        const bool over = inBox() && !open;
        box(g, bx, by, bw, bh, open || over ? red : edge);
        text(g, p.name, W / 2, by + bh / 2 + 2, 28, cream, .3f);
        const float cx = bx + bw - 26, cy = by + bh / 2 + (open ? 3 : -3), d = open ? -6 : 6; g.beginPath(); g.moveTo(cx - 7, cy); g.lineTo(cx, cy + d); g.lineTo(cx + 7, cy); g.strokeColor(over || open ? red : Color(200, 200, 200)); g.strokeWidth(2.4f); g.stroke();
        if (!open) text(g, p.info, W / 2, by + bh + 16, 17, dim, .2f);
        else { const float rh = rowH(), y0 = by + bh + 6; const int hot = rowAt(), cur = pedalIndex(v[pModel]);
            g.beginPath(); g.rect(bx - 24, y0 - 10, bw + 48, rh * kNumPedals + 50); g.fillPaint(g.boxGradient(bx, y0 + 6, bw, rh * kNumPedals, 8, 24, Color(0, 0, 0, .9f), Color(0, 0, 0, 0.f))); g.fill();
            box(g, bx, y0, bw, rh * kNumPedals, edge);
            for (int k = 0; k < kNumPedals; k++) { const float y = y0 + k * rh; if (k == hot) { g.beginPath(); g.rect(bx + 4, y + 3, bw - 8, rh - 6); g.fillColor(Color(168, 22, 24)); g.fill(); }
                if (k == cur) { g.beginPath(); g.circle(bx + 22, y + rh / 2, 4); g.fillColor(k == hot ? Color(255, 240, 224) : red); g.fill(); }
                text(g, kPedals[k]->name, W / 2, y + rh / 2 + 1, std::min(25.f, rh * .62f), k == hot ? Color(255, 240, 224) : cream, .3f); } }
        g.restore();
    }

    bool open = false;
private:
    const Color cream{240, 230, 210}, dim{160, 150, 138}, red{226, 52, 44}, edge{150, 30, 32};
    NanoImage panel, crest, knob, foot; bool ready = false; float sc = 1, ox = 0, oy = 0, mx = -1, my = -1, dragValue = 0, dragY = 0, dragX = 0; int lastHit = -1, touched = -1; double lastTime = -9, touchTime = -9;

    void point(double x, double y) { mx = (float)((x - ox) / sc); my = (float)((y - oy) / sc); }
    bool inBox() const { return mx > bx && mx < bx + bw && my > by && my < by + bh; }
    int rowAt() const { const float y0 = by + bh + 6; if (!open || mx < bx || mx > bx + bw || my < y0) return -1; const int k = (int)((my - y0) / rowH()); return k < kNumPedals ? k : -1; }
    static bool isHit(const Item& i, float x, float y) { return std::hypot(x - i.x, y - i.y) < i.r; }
    bool hit(const Item& i) const { return isHit(i, mx, my); }
    static float clamp(int p, float x) { return std::min(kParams[p].max, std::max(kParams[p].min, x)); }
    void set(int p, float x) { v[p] = x; host.uiSet(p, x); }
    void once(int p, float x) { host.uiBegin(p); set(p, x); host.uiEnd(p); }

    static void image(NanoVG& g, const NanoImage& im, float x, float y, float w, float h, float alpha = 1) { g.beginPath(); g.rect(x, y, w, h); g.fillPaint(g.imagePattern(x, y, w, h, 0, im, alpha)); g.fill(); }
    static void text(NanoVG& g, const char* s, float x, float y, float size, const Color& c, float spacing) { g.fontSize(size); g.textLetterSpacing(spacing); g.textAlign(NanoVG::ALIGN_CENTER | NanoVG::ALIGN_MIDDLE); g.fillColor(c); g.text(x + spacing / 2, y, s, nullptr); }
    static void box(NanoVG& g, float x, float y, float w, float h, const Color& edge) { g.beginPath(); g.rect(x, y, w, h); g.fillColor(Color(9, 7, 7)); g.fill(); g.strokeColor(edge); g.strokeWidth(1.5f); g.stroke(); }

    void drawKnob(NanoVG& g, const Item& i) {
        const ParamInfo& q = kParams[i.param]; const float t = (v[i.param] - q.min) / (q.max - q.min), pi = 3.14159265f; const int N = i.steps ? (int)i.steps->size() - 1 : 10, at = (int)std::lround(t * N), major = i.steps ? 1 : 5;
        for (int k = 0; k <= N; k++) { const float a = (-.75f + 1.5f * k / N) * pi, s = std::sin(a), c = -std::cos(a), r0 = i.r + 2, r1 = i.r + (k % major ? 6 : 9);
            g.beginPath(); g.moveTo(i.x + s * r0, i.y + c * r0); g.lineTo(i.x + s * r1, i.y + c * r1); g.strokeColor(i.steps && k == at ? red : k % major ? Color(120, 116, 110) : Color(205, 200, 190)); g.strokeWidth(k % major ? 1.2f : 2.f); g.stroke(); }
        image(g, knob, i.x - i.r, i.y - i.r, i.r * 2, i.r * 2);
        g.save(); g.translate(i.x, i.y); g.rotate((-.75f + 1.5f * (i.steps ? (float)at / N : t)) * pi); const float r = i.r;       // black triangle engraved near the rim
        g.beginPath(); g.moveTo(0, -r * .52f); g.lineTo(r * .11f, -r * .32f); g.lineTo(-r * .11f, -r * .32f); g.closePath(); g.fillColor(Color(14, 14, 14)); g.fill();
        g.beginPath(); g.moveTo(0, -r * .88f); g.lineTo(0, -r * .76f); g.strokeColor(Color(14, 14, 14)); g.strokeWidth(std::max(1.8f, r * .05f)); g.stroke(); g.restore();
        const bool show = drag == i.param || (touched == i.param && now - touchTime < 1.0) || (drag < 0 && !open && hit(i)); char b[24];
        if (show) std::snprintf(b, sizeof b, "%.1f", v[i.param]);
        text(g, !show ? i.label : i.steps ? (*i.steps)[at] : b, i.x, i.y + i.r + 21, 24, show ? Color(255, 92, 74) : cream, .3f);
    }
    void lamp(NanoVG& g, float x, float y, bool on, float k) {
        if (on) { g.beginPath(); g.circle(x, y, 30 * k); g.fillPaint(g.radialGradient(x, y, 4 * k, 30 * k, Color(255, 40, 30, .55f), Color(255, 20, 10, 0.f))); g.fill(); }
        g.beginPath(); g.circle(x, y, 9 * k); g.fillColor(Color(150, 150, 150)); g.fill();
        g.beginPath(); g.circle(x, y, 6.5f * k); g.fillPaint(on ? g.radialGradient(x - 1, y - 2, 0, 8 * k, Color(255, 214, 200), Color(240, 26, 20)) : g.radialGradient(x - 1, y - 2, 0, 8 * k, Color(84, 26, 24), Color(34, 8, 8))); g.fill();
    }
    void drawSwitch(NanoVG& g, const Item& i, bool powered) {       // a small footswitch with its own lamp
        const bool on = v[i.param] > .5f; lamp(g, i.x, lampY + 6, on && powered, .8f);
        image(g, foot, i.x - i.r, i.y - i.r, i.r * 2, i.r * 2); text(g, i.label, i.x, 812, 19, on ? cream : dim, .3f);
    }
};
