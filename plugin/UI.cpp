#include "DistrhoUI.hpp"
#include "../ui/PanelUI.h"
#include <chrono>
START_NAMESPACE_DISTRHO
class DistortionMasterUI : public UI, PanelHost {
    PanelUI ui; std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now(); double last = 0;
    double t() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
    // With display scaling no resize event may arrive, so always match the real window.
    void follow() { const auto w = getWindow().getSize(); if (w.getWidth() > 1 && w.getHeight() > 1 && (w.getWidth() != getWidth() || w.getHeight() != getHeight())) Widget::setSize(w); }
public:
    DistortionMasterUI() : UI((uint)PanelUI::W, (uint)PanelUI::H), ui(*this) {
        const double s = getScaleFactor(); setGeometryConstraints(290, 420, true); if (s != 1.0) setSize((uint)(PanelUI::W * s), (uint)(PanelUI::H * s)); follow(); }
    ~DistortionMasterUI() override { if (ui.drag >= 0) editParameter(ui.drag, false); }
protected:
    void uiBegin(int i) override { editParameter(i, true); }
    void uiEnd(int i) override { editParameter(i, false); }
    void uiSet(int i, float v) override { setParameterValue(i, v); repaint(); }
    void parameterChanged(uint32_t i, float v) override { if (i < pCount && (int)i != ui.drag) { ui.v[i] = v; repaint(); } }
    void uiIdle() override { follow(); if (t() - last > .1) { last = t(); repaint(); } }     // slow refresh; input repaints at once
    void onNanoDisplay() override { ui.draw(*this, getWidth(), getHeight(), t()); }
    bool onMouse(const MouseEvent& e) override { if (e.button != 1) return false; ui.now = t(); ui.fine = e.mod & kModifierShift; ui.mouse(e.press, e.pos.getX(), e.pos.getY()); repaint(); return true; }
    bool onMotion(const MotionEvent& e) override { ui.now = t(); ui.fine = e.mod & kModifierShift; ui.motion(e.pos.getX(), e.pos.getY()); repaint(); return ui.drag >= 0; }
    bool onScroll(const ScrollEvent& e) override { const double d = e.delta.getY(); if (d == 0) return false; ui.now = t(); ui.fine = e.mod & kModifierShift; ui.wheel(e.pos.getX(), e.pos.getY(), d); repaint(); return true; }
    bool onKeyboard(const KeyboardEvent& e) override { return e.press && ui.key(e.key); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DistortionMasterUI)
};
UI* createUI() { return new DistortionMasterUI(); }
END_NAMESPACE_DISTRHO
