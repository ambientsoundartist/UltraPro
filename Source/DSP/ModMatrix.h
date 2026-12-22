#pragma once

#include <array>
#include <cstdint>

namespace up94 {

enum class ModSource : uint8_t {
    None = 0,
    FunctionGen1,
    FunctionGen2,
    AuxEnv,
    LFO1,
    LFO2,
    Velocity,
    KeyTrack,
    ModWheel,
    Aftertouch,
    PitchWheel
};

enum class ModDest : uint8_t {
    None = 0,
    FilterFreq,
    FilterMorph,
    FilterTransform2,
    Pitch,
    AmpVolume,
    AmpPan,
    LFO1Rate
};

struct PatchCord {
    ModSource source = ModSource::None;
    ModDest dest = ModDest::None;
    float amount = 0.0f; // -1.0 .. +1.0
};

struct ModSourcesState {
    float fg1 = 0.0f;
    float fg2 = 0.0f;
    float auxEnv = 0.0f;
    float lfo1 = 0.0f;
    float lfo2 = 0.0f;
    float velocity = 0.0f;
    float keyTrack = 0.0f;
    float modWheel = 0.0f;
    float aftertouch = 0.0f;
    float pitchWheel = 0.0f;

    float get(ModSource s) const noexcept {
        switch (s) {
            case ModSource::FunctionGen1: return fg1;
            case ModSource::FunctionGen2: return fg2;
            case ModSource::AuxEnv:       return auxEnv;
            case ModSource::LFO1:         return lfo1;
            case ModSource::LFO2:         return lfo2;
            case ModSource::Velocity:     return velocity;
            case ModSource::KeyTrack:     return keyTrack;
            case ModSource::ModWheel:     return modWheel;
            case ModSource::Aftertouch:   return aftertouch;
            case ModSource::PitchWheel:   return pitchWheel;
            case ModSource::None:
            default:                      return 0.0f;
        }
    }
};

class ModMatrix {
public:
    static constexpr int kMaxCords = 12;
    std::array<PatchCord, kMaxCords> cords{};

    float sumFor(ModDest dest, const ModSourcesState& st) const noexcept {
        float sum = 0.0f;
        for (const auto& c : cords) {
            if (c.dest == dest && c.source != ModSource::None) {
                sum += st.get(c.source) * c.amount;
            }
        }
        return sum;
    }
};

} // namespace up94
