#include "DistrhoPlugin.hpp"
#include "../dsp/Processor.h"
START_NAMESPACE_DISTRHO
class DistortionMaster : public Plugin {
    Processor proc;
public:
    DistortionMaster() : Plugin(pCount, 0, 0) { proc.prepare(getSampleRate()); }
protected:
    const char* getLabel() const override { return "DistortionMaster"; }
    const char* getDescription() const override { return "Classic distortion pedals simulated from their circuits."; }
    const char* getMaker() const override { return "LexLongcoding"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }
    void initAudioPort(bool input, uint32_t i, AudioPort& port) override { port.groupId = kPortGroupStereo; Plugin::initAudioPort(input, i, port); }
    void initParameter(uint32_t i, Parameter& q) override {
        if (i == pBypass) { q.initDesignation(kParameterDesignationBypass); return; }
        const ParamInfo& k = kParams[i]; q.hints = kParameterIsAutomatable; q.name = k.name; q.symbol = k.symbol;
        q.ranges.def = k.def; q.ranges.min = k.min; q.ranges.max = k.max;
        if (i >= pKnob && i <= pSwitch2 && !slotInUse(i <= pSwitch1 - 1 ? i - pKnob : Switch1 + i - pSwitch1)) q.hints |= kParameterIsHidden;   // reserved for future pedals
        if (i == pSwitch1 || i == pSwitch2) q.hints |= kParameterIsBoolean | kParameterIsInteger;
        if (i == pModel) { q.hints |= kParameterIsInteger; auto* e = new ParameterEnumerationValue[kNumPedals];
            for (int n = 0; n < kNumPedals; n++) { e[n].value = (float)n; e[n].label = kPedals[n]->name; } q.enumValues.count = kNumPedals; q.enumValues.values = e; }
    }
    float getParameterValue(uint32_t i) const override { return proc.par[i].load(std::memory_order_relaxed); }
    void setParameterValue(uint32_t i, float v) override { if (i < pCount) proc.par[i].store(v, std::memory_order_relaxed); }
    void activate() override { proc.prepare(getSampleRate()); }
    void sampleRateChanged(double r) override { proc.prepare(r); }
    void run(const float** in, float** out, uint32_t n) override { proc.run(in, out, (int)n); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DistortionMaster)
};
Plugin* createPlugin() { return new DistortionMaster(); }
END_NAMESPACE_DISTRHO
