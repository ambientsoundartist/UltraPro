#pragma once

#include <array>
#include <cstdint>
#include <algorithm>

namespace up94 {

// UltraProteus (FI434 Rev. A) separate 10 Note-On + 10 Realtime PatchCord Matrix.
// Hardware rule: Morph Offset is the ONLY filter coordinate in Realtime;
// Tone, Filter Freq (Transform 1), Transform 2, and Filter Level are Note-On only.

enum class NoteOnSource : uint8_t {
    Off = 0,
    Key,
    Velocity,
    PitchWheel,
    ModWheel,
    MidiA,
    MidiB,
    MidiC,
    MidiD,
    // v0.9.8 appended manual Note-On sources
    MonoPressure,
    Count
};

enum class NoteOnDest : uint8_t {
    Off = 0,
    PriPitch,
    SecPitch,
    PriTone,
    SecTone,
    PriFilterFreq,
    SecFilterFreq,
    PriTransform2,
    SecTransform2,
    PriFilterLevel,
    SecFilterLevel,
    PriAttack,
    SecAttack,
    PriDecay,
    SecDecay,
    PriRelease,
    SecRelease,
    LayerMix,
    Crossfade,
    // v0.9.8 appended manual Note-On destinations (zero index shift for existing .up94 presets)
    Pitch,
    Volume,
    PriVolume,
    SecVolume,
    Attack,
    Decay,
    Release,
    LFO1Amt,
    LFO1Rate,
    LFO2Amt,
    LFO2Rate,
    AuxAmt,
    AuxAttack,
    AuxDecay,
    AuxRelease,
    FG1Amt,
    FG2Amt,
    PortRate,
    PriPortRate,
    SecPortRate,
    Morph,
    PriMorph,
    SecMorph,
    Pan,
    PriPan,
    SecPan,
    SampleStart,
    PriSampleStart,
    SecSampleStart,
    Tone,
    FilterLevel,
    FilterFreq,
    FilterTransform2,
    Count
};

enum class RealtimeSource : uint8_t {
    Off = 0,
    PitchWheel,
    ModWheel,
    Aftertouch,
    LFO1,
    LFO2,
    FG1,
    FG2,
    AuxEnv,
    MidiA,
    MidiB,
    MidiC,
    MidiD,
    // v0.9.8 appended manual Realtime sources
    PolyPressure,
    Count
};

enum class RealtimeDest : uint8_t {
    Off = 0,
    PriPitch,
    SecPitch,
    PriMorph,
    SecMorph,
    AmpVolume,
    LayerMix,
    LFO1Rate,
    LFO2Rate,
    LFO1Amt,
    LFO2Amt,
    Crossfade,
    // v0.9.8 appended manual Realtime destinations
    Pitch,
    PriVolume,
    SecVolume,
    Attack,
    PriAttack,
    SecAttack,
    Decay,
    PriDecay,
    SecDecay,
    Release,
    PriRelease,
    SecRelease,
    AuxAmt,
    AuxAttack,
    AuxDecay,
    AuxRelease,
    FG1Amt,
    FG2Amt,
    PortRate,
    PriPortRate,
    SecPortRate,
    Morph,
    Pan,
    PriPan,
    SecPan,
    Count
};

struct NoteOnCord {
    NoteOnSource source = NoteOnSource::Off;
    NoteOnDest dest = NoteOnDest::Off;
    float amount = 0.0f; // -128 .. +127 (hardware scale)
};

struct RealtimeCord {
    RealtimeSource source = RealtimeSource::Off;
    RealtimeDest dest = RealtimeDest::Off;
    float amount = 0.0f; // -128 .. +127 (hardware scale)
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
    float polyPressure = 0.0f;
    float pitchWheel = 0.0f;
    float midiA = 0.0f;
    float midiB = 0.0f;
    float midiC = 0.0f;
    float midiD = 0.0f;

    float getNoteOn(NoteOnSource s) const noexcept {
        switch (s) {
            case NoteOnSource::Key:        return keyTrack;
            case NoteOnSource::Velocity:   return velocity;
            case NoteOnSource::PitchWheel: return pitchWheel;
            case NoteOnSource::ModWheel:   return modWheel;
            case NoteOnSource::MidiA:      return midiA;
            case NoteOnSource::MidiB:      return midiB;
            case NoteOnSource::MidiC:      return midiC;
            case NoteOnSource::MidiD:        return midiD;
            case NoteOnSource::MonoPressure: return aftertouch;
            case NoteOnSource::Off:
            default:                         return 0.0f;
        }
    }

    float getRealtime(RealtimeSource s) const noexcept {
        switch (s) {
            case RealtimeSource::PitchWheel: return pitchWheel;
            case RealtimeSource::ModWheel:   return modWheel;
            case RealtimeSource::Aftertouch: return aftertouch;
            case RealtimeSource::LFO1:       return lfo1;
            case RealtimeSource::LFO2:       return lfo2;
            case RealtimeSource::FG1:        return fg1;
            case RealtimeSource::FG2:        return fg2;
            case RealtimeSource::AuxEnv:     return auxEnv;
            case RealtimeSource::MidiA:      return midiA;
            case RealtimeSource::MidiB:      return midiB;
            case RealtimeSource::MidiC:      return midiC;
            case RealtimeSource::MidiD:        return midiD;
            case RealtimeSource::PolyPressure: return polyPressure;
            case RealtimeSource::Off:
            default:                           return 0.0f;
        }
    }
};

class ModMatrix {
public:
    static constexpr int kNumNoteOnCords = 10;
    static constexpr int kNumRealtimeCords = 10;

    std::array<NoteOnCord, kNumNoteOnCords> noteOnCords{};
    std::array<RealtimeCord, kNumRealtimeCords> realtimeCords{};

    float sumNoteOn(NoteOnDest dest, const ModSourcesState& st) const noexcept {
        float sum = 0.0f;
        for (const auto& c : noteOnCords) {
            if (c.dest == dest && c.source != NoteOnSource::Off && c.amount != 0.0f) {
                sum += st.getNoteOn(c.source) * (c.amount / 127.0f);
            }
        }
        return sum;
    }

    float sumRealtime(RealtimeDest dest, const ModSourcesState& st) const noexcept {
        float sum = 0.0f;
        for (const auto& c : realtimeCords) {
            if (c.dest == dest && c.source != RealtimeSource::Off && c.amount != 0.0f) {
                sum += st.getRealtime(c.source) * (c.amount / 127.0f);
            }
        }
        return sum;
    }

    bool hasNoteOnDest(NoteOnDest d) const noexcept {
        for (const auto& c : noteOnCords)
            if (c.source != NoteOnSource::Off && c.dest == d && std::abs(c.amount) > 0.001f)
                return true;
        return false;
    }

    // Evaluates 0..1 threshold value for Cross-Switch Note-On (Key/Velocity/CC/etc.)
    float evalXSwitchNoteOn(const ModSourcesState& st, int midiNote, float vel01) const noexcept {
        for (const auto& c : noteOnCords) {
            if (c.dest == NoteOnDest::Crossfade && c.source != NoteOnSource::Off && std::abs(c.amount) > 0.001f) {
                switch (c.source) {
                    case NoteOnSource::Key:      return static_cast<float>(midiNote) / 127.0f;
                    case NoteOnSource::Velocity: return vel01;
                    default:                     return std::clamp(st.getNoteOn(c.source), 0.0f, 1.0f);
                }
            }
        }
        return -1.0f; // no Note-On cord assigned to Crossfade
    }

    bool hasRealtimeDest(RealtimeDest d) const noexcept {
        for (const auto& c : realtimeCords)
            if (c.source != RealtimeSource::Off && c.dest == d && std::abs(c.amount) > 0.001f)
                return true;
        return false;
    }

    void sumAllRealtime(const ModSourcesState& st, std::array<float, static_cast<size_t>(RealtimeDest::Count)>& out) const noexcept {
        out.fill(0.0f);
        for (const auto& c : realtimeCords) {
            if (c.source != RealtimeSource::Off && c.dest != RealtimeDest::Off && c.amount != 0.0f) {
                out[static_cast<size_t>(c.dest)] += st.getRealtime(c.source) * (c.amount * (1.0f / 127.0f));
            }
        }
    }

    static const char* noteOnSourceName(int i) noexcept {
        static const char* kNames[] = {
            "Off", "Key", "Velocity", "PitchWhl", "ModWhl",
            "MIDI A (CC1)", "MIDI B (CC2)", "MIDI C (CC3)", "MIDI D (CC4)",
            "Mono Press"
        };
        return kNames[std::clamp(i, 0, static_cast<int>(NoteOnSource::Count) - 1)];
    }

    static const char* noteOnDestName(int i) noexcept {
        static const char* kNames[] = {
            "Off", "Pri Pitch", "Sec Pitch", "Pri Tone*", "Sec Tone*",
            "Pri Freq*", "Sec Freq*", "Pri Xform2*", "Sec Xform2*",
            "Pri Level*", "Sec Level*", "Pri Attack*", "Sec Attack*",
            "Pri Decay*", "Sec Decay*", "Pri Rel*", "Sec Rel*", "Layer Mix*", "Crossfade*",
            "Pitch", "Volume", "Pri Volume", "Sec Volume",
            "Attack*", "Decay*", "Release*",
            "LFO 1 Amt", "LFO 1 Rate", "LFO 2 Amt", "LFO 2 Rate",
            "Aux Amt", "Aux Atk*", "Aux Dec*", "Aux Rel*",
            "FG 1 Amt", "FG 2 Amt",
            "Port Rate", "Pri Port Rate", "Sec Port Rate",
            "Morph", "Pri Morph", "Sec Morph",
            "Pan", "Pri Pan", "Sec Pan",
            "Sample Start*", "Pri Start*", "Sec Start*",
            "Tone*", "Level*", "Freq*", "Xform2*"
        };
        return kNames[std::clamp(i, 0, static_cast<int>(NoteOnDest::Count) - 1)];
    }

    static const char* realtimeSourceName(int i) noexcept {
        static const char* kNames[] = {
            "Off", "PitchWhl", "ModWhl", "Mono Press",
            "LFO 1", "LFO 2", "FG 1", "FG 2", "Aux Env",
            "MIDI A (CC1)", "MIDI B (CC2)", "MIDI C (CC3)", "MIDI D (CC4)",
            "Poly Press"
        };
        return kNames[std::clamp(i, 0, static_cast<int>(RealtimeSource::Count) - 1)];
    }

    static const char* realtimeDestName(int i) noexcept {
        static const char* kNames[] = {
            "Off", "Pri Pitch", "Sec Pitch", "Pri Morph", "Sec Morph",
            "Amp Vol", "Layer Mix", "LFO 1 Rate", "LFO 2 Rate", "LFO 1 Amt", "LFO 2 Amt", "Crossfade",
            "Pitch", "Pri Volume", "Sec Volume",
            "Attack", "Pri Attack", "Sec Attack",
            "Decay", "Pri Decay", "Sec Decay",
            "Release", "Pri Release", "Sec Release",
            "Aux Amt", "Aux Atk", "Aux Dec", "Aux Rel",
            "FG 1 Amt", "FG 2 Amt",
            "Port Rate", "Pri Port Rate", "Sec Port Rate",
            "Morph",
            "Pan", "Pri Pan", "Sec Pan"
        };
        return kNames[std::clamp(i, 0, static_cast<int>(RealtimeDest::Count) - 1)];
    }
};

} // namespace up94
