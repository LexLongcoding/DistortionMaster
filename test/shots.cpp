// Opens the panel in a window and saves a picture of each state (PPM files).
#include "Application.hpp"
#include "OpenGL-include.hpp"
#include "../ui/PanelUI.h"
#include <cstdlib>
struct Shot : NanoStandaloneWindow, IdleCallback, PanelHost {
    PanelUI ui; Application& app; int step = 0, wait = 0; const char* dir;
    Shot(Application& a, const char* d, int w) : NanoStandaloneWindow(a), ui(*this), app(a), dir(d) { setSize(w, w * 42 / 29); addIdleCallback(this, 40); done(); }
    void uiBegin(int) override {} void uiSet(int, float) override {} void uiEnd(int) override {}
    void click(float x, float y) { const float s = getWidth() / PanelUI::W; ui.mouse(true, x * s, y * s); ui.mouse(false, x * s, y * s); }
    void setup() { for (int i = 0; i < pCount; i++) ui.v[i] = kParams[i].def; ui.open = false; if (step < kNumPedals) ui.v[pModel] = (float)step;
        if (step == 1) ui.v[pSwitch1] = 1; if (step == 0) { ui.v[pKnob] = 7; ui.v[pKnob + 1] = 3; }
        if (step == kNumPedals) { click(290, 127); ui.motion(290 * getWidth() / 580.f, 262 * getWidth() / 580.f); } if (step == kNumPedals + 1) { ui.v[pModel] = 3; click(290, 758); ui.motion(1, 1); } }
    void idleCallback() override { repaint(); }
    // Advances only on frames that were really drawn. The picture is read back from the previous frame's buffer.
    void onNanoDisplay() override {
        if (wait == 0) setup(); ui.draw(*this, getWidth(), getHeight(), step * 10 + wait);
        if (++wait < 4) return; wait = 0; NanoVG& g = *this; g.endFrame(); const int w = getWidth(), h = getHeight(); std::vector<unsigned char> p(w * h * 3); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, p.data()); g.beginFrame(w, h);
        char b[300]; std::snprintf(b, sizeof b, "%s/shot%d.ppm", dir, step); if (FILE* f = std::fopen(b, "wb")) { std::fprintf(f, "P6 %d %d 255\n", w, h); for (int y = h - 1; y >= 0; y--) std::fwrite(&p[y * w * 3], 3, w, f); std::fclose(f); }
        if (++step == kNumPedals + 2) std::_Exit(0); }
};
int main(int n, char** a) { Application app(true); Shot s(app, n > 1 ? a[1] : ".", n > 2 ? atoi(a[2]) + 0 : 580); s.show(); app.exec(); }
