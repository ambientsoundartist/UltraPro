#pragma once

#include "SampleOscillator.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <sstream>
#include <fstream>
#include <limits>

namespace up94 {

struct ZoneRangeView {
    int loKey = 0;
    int hiKey = 127;
    int loVel = 0;
    int hiVel = 127;
    int rootKey = 60;
};

// One multisample zone: holds stereo/mono PCM buffers plus key/velocity range
// and per-region tuning/gain/pan metadata. A single WAV file is simply a
// MultiSample containing 1 zone covering [0..127] x [0..127].
struct SampleZone {
    std::vector<float> dataL;
    std::vector<float> dataR; // empty when mono
    double sampleRate = 44100.0;
    double rootMidiNote = 60.0;
    int loKey = 0;
    int hiKey = 127;
    int loVel = 0;
    int hiVel = 127;
    SampleLoopInfo loop{};
    float tuneCents = 0.0f;   // tune= (cents) + transpose= * 100
    float gainLinear = 1.0f;  // volume= (dB -> linear)
    float panOffset = 0.0f;   // pan= (-100..+100 -> -1..+1)
    bool hasExplicitLoopMode = false;
    bool loopEnabledOverride = true;
    std::string name;

    bool hasAudio() const noexcept { return !dataL.empty(); }
    bool isStereo() const noexcept { return !dataR.empty() && dataR.size() == dataL.size(); }
};

// Clean-room multi-zone sample container used by both single WAVs (1 zone)
// and SFZ multisample banks (N key/velocity zones). Zero extra CPU per sample:
// zone lookup happens only once at Note-On.
class MultiSample {
public:
    bool isEmpty() const noexcept { return zones.empty(); }
    size_t size() const noexcept { return zones.size(); }

    void clear() noexcept { zones.clear(); }

    void setSingleZone(SampleZone z) {
        zones.clear();
        if (z.hasAudio())
            zones.push_back(std::move(z));
    }

    void addZone(SampleZone z) {
        if (z.hasAudio())
            zones.push_back(std::move(z));
    }

    const std::vector<SampleZone>& getZones() const noexcept { return zones; }

    // Find best-matching zone for a Note-On MIDI note (0..127) and velocity (0..127).
    // For single-WAV banks (1 zone), always returns that zone so behavior matches v1.0.0.
    // For multi-zone banks, matches [loKey..hiKey] x [loVel..hiVel] preferring the
    // narrowest key/velocity span when overlapping regions exist.
    const SampleZone* findZone(int midiNote, int vel127) const noexcept {
        if (zones.empty()) return nullptr;
        if (zones.size() == 1) return &zones[0];

        const SampleZone* best = nullptr;
        int bestArea = std::numeric_limits<int>::max();
        for (const auto& z : zones) {
            if (midiNote >= z.loKey && midiNote <= z.hiKey &&
                vel127   >= z.loVel && vel127   <= z.hiVel) {
                const int keySpan = std::max(1, z.hiKey - z.loKey + 1);
                const int velSpan = std::max(1, z.hiVel - z.loVel + 1);
                const int area = keySpan * velSpan;
                if (area < bestArea) {
                    bestArea = area;
                    best = &z;
                }
            }
        }
        return best;
    }

    std::vector<ZoneRangeView> getZoneRanges() const {
        std::vector<ZoneRangeView> out;
        out.reserve(zones.size());
        for (const auto& z : zones) {
            out.push_back({ z.loKey, z.hiKey, z.loVel, z.hiVel,
                            static_cast<int>(std::llround(z.rootMidiNote)) });
        }
        return out;
    }

    // Parse SFZ note token: integer MIDI note ("60") or note name ("C4", "c#3", "Eb2", "C-1").
    // Uses standard SFZ convention: C4 = 60, C-1 = 0.
    static int parseNoteName(const std::string& raw, int fallback = 60) noexcept {
        if (raw.empty()) return fallback;
        std::string s;
        s.reserve(raw.size());
        for (char c : raw) {
            if (!std::isspace(static_cast<unsigned char>(c)))
                s.push_back(c);
        }
        if (s.empty()) return fallback;

        // Pure integer (including optional leading minus)
        bool isNum = true;
        for (size_t i = 0; i < s.size(); ++i) {
            if (i == 0 && s[i] == '-' && s.size() > 1) continue;
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) { isNum = false; break; }
        }
        if (isNum) {
            try { return std::clamp(std::stoi(s), 0, 127); }
            catch (...) { return fallback; }
        }

        const char letter = static_cast<char>(std::tolower(static_cast<unsigned char>(s[0])));
        int base = -1;
        switch (letter) {
            case 'c': base = 0; break;
            case 'd': base = 2; break;
            case 'e': base = 4; break;
            case 'f': base = 5; break;
            case 'g': base = 7; break;
            case 'a': base = 9; break;
            case 'b': base = 11; break;
            default: return fallback;
        }
        size_t pos = 1;
        if (pos < s.size()) {
            if (s[pos] == '#') { base += 1; ++pos; }
            else if (s[pos] == 'b' || s[pos] == 'B') { base -= 1; ++pos; }
        }
        if (pos >= s.size()) return fallback;
        try {
            const int octave = std::stoi(s.substr(pos));
            return std::clamp((octave + 1) * 12 + base, 0, 127);
        } catch (...) {
            return fallback;
        }
    }

    // Lightweight parsed SFZ region descriptor (audio loaded separately by host/processor).
    struct SfzRegionSpec {
        std::string samplePath; // relative or absolute, forward slashes
        int loKey = 0;
        int hiKey = 127;
        int loVel = 0;
        int hiVel = 127;
        int pitchKeyCenter = -1; // -1 means unset (use WAV smpl root or 60)
        float tuneCents = 0.0f;
        float transposeSt = 0.0f;
        float volumeDb = 0.0f;
        float panPct = 0.0f; // -100..+100
        bool hasLoopStart = false;
        size_t loopStart = 0;
        bool hasLoopEnd = false;
        size_t loopEndIncl = 0;
        bool hasLoopMode = false;
        bool loopEnabled = true;
    };

    // Pure C++ SFZ parser supporting <control>, <global>, <group>, <region>,
    // // comments, spaces in sample= filenames, and cascading defaults.
    static std::vector<SfzRegionSpec> parseSfzText(const std::string& text) {
        std::vector<SfzRegionSpec> regions;
        std::string defaultPath;
        SfzRegionSpec globalSpec{};
        SfzRegionSpec groupSpec{};
        SfzRegionSpec curSpec{};

        enum class Sec { None, Control, Global, Group, Region };
        Sec sec = Sec::None;

        auto flushRegion = [&]() {
            if (sec == Sec::Region && !curSpec.samplePath.empty()) {
                if (!defaultPath.empty()) {
                    std::string p = defaultPath;
                    if (!p.empty() && p.back() != '/' && p.back() != '\\') p.push_back('/');
                    if (curSpec.samplePath.find(':') == std::string::npos &&
                        curSpec.samplePath[0] != '/' && curSpec.samplePath[0] != '\\') {
                        curSpec.samplePath = p + curSpec.samplePath;
                    }
                }
                for (char& ch : curSpec.samplePath) if (ch == '\\') ch = '/';
                regions.push_back(curSpec);
            }
        };

        auto applyOpcode = [&](const std::string& keyRaw, const std::string& valRaw) {
            std::string k;
            k.reserve(keyRaw.size());
            for (char c : keyRaw) k.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));

            std::string v = valRaw;
            while (!v.empty() && std::isspace(static_cast<unsigned char>(v.front()))) v.erase(v.begin());
            while (!v.empty() && std::isspace(static_cast<unsigned char>(v.back()))) v.pop_back();

            if (sec == Sec::Control) {
                if (k == "default_path") defaultPath = v;
                return;
            }
            SfzRegionSpec* dst = (sec == Sec::Global) ? &globalSpec
                               : (sec == Sec::Group)  ? &groupSpec
                               : (sec == Sec::Region) ? &curSpec
                               : nullptr;
            if (dst == nullptr) return;

            try {
                if (k == "sample") {
                    dst->samplePath = v;
                } else if (k == "key") {
                    const int n = parseNoteName(v, 60);
                    dst->loKey = n;
                    dst->hiKey = n;
                    dst->pitchKeyCenter = n;
                } else if (k == "lokey") {
                    dst->loKey = parseNoteName(v, 0);
                } else if (k == "hikey") {
                    dst->hiKey = parseNoteName(v, 127);
                } else if (k == "pitch_keycenter") {
                    dst->pitchKeyCenter = parseNoteName(v, 60);
                } else if (k == "lovel") {
                    dst->loVel = std::clamp(std::stoi(v), 0, 127);
                } else if (k == "hivel") {
                    dst->hiVel = std::clamp(std::stoi(v), 0, 127);
                } else if (k == "tune") {
                    dst->tuneCents = std::stof(v);
                } else if (k == "transpose") {
                    dst->transposeSt = std::stof(v);
                } else if (k == "volume") {
                    dst->volumeDb = std::stof(v);
                } else if (k == "pan") {
                    dst->panPct = std::clamp(std::stof(v), -100.0f, 100.0f);
                } else if (k == "loop_start") {
                    dst->hasLoopStart = true;
                    dst->loopStart = static_cast<size_t>(std::max<long long>(0, std::stoll(v)));
                } else if (k == "loop_end") {
                    dst->hasLoopEnd = true;
                    dst->loopEndIncl = static_cast<size_t>(std::max<long long>(0, std::stoll(v)));
                } else if (k == "loop_mode") {
                    std::string vl;
                    for (char c : v) vl.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
                    dst->hasLoopMode = true;
                    dst->loopEnabled = (vl != "no_loop" && vl != "one_shot");
                }
            } catch (...) {}
        };

        auto parseTokenLine = [&](const std::string& line) {
            // Strip // comments
            std::string clean = line;
            const auto cPos = clean.find("//");
            if (cPos != std::string::npos) clean.resize(cPos);

            size_t i = 0;
            const size_t len = clean.size();
            while (i < len) {
                while (i < len && std::isspace(static_cast<unsigned char>(clean[i]))) ++i;
                if (i >= len) break;

                if (clean[i] == '<') {
                    const auto endTag = clean.find('>', i);
                    if (endTag == std::string::npos) break;
                    std::string tag = clean.substr(i + 1, endTag - i - 1);
                    for (char& c : tag) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                    flushRegion();
                    if (tag == "control")     sec = Sec::Control;
                    else if (tag == "global") { sec = Sec::Global; globalSpec = {}; groupSpec = {}; }
                    else if (tag == "group")  { sec = Sec::Group;  groupSpec = globalSpec; }
                    else if (tag == "region") { sec = Sec::Region; curSpec = groupSpec; }
                    else sec = Sec::None;
                    i = endTag + 1;
                    continue;
                }

                // Read opcode=value (handling spaces inside sample=... / default_path=...)
                const auto eq = clean.find('=', i);
                if (eq == std::string::npos) break;
                std::string key = clean.substr(i, eq - i);
                while (!key.empty() && std::isspace(static_cast<unsigned char>(key.back()))) key.pop_back();
                std::string kLow = key;
                for (char& c : kLow) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

                size_t valStart = eq + 1;
                size_t valEnd = len;

                if (kLow == "sample" || kLow == "default_path") {
                    // Advance until next " <tag>" or " opcode=" pattern
                    size_t j = valStart;
                    while (j < len) {
                        if (clean[j] == '<') { valEnd = j; break; }
                        if (std::isspace(static_cast<unsigned char>(clean[j]))) {
                            size_t peek = j;
                            while (peek < len && std::isspace(static_cast<unsigned char>(clean[peek]))) ++peek;
                            if (peek < len && clean[peek] == '<') { valEnd = j; break; }
                            size_t nextEq = clean.find('=', peek);
                            if (nextEq != std::string::npos) {
                                bool validKey = (nextEq > peek);
                                for (size_t q = peek; q < nextEq; ++q) {
                                    const char ch = clean[q];
                                    if (!std::isalnum(static_cast<unsigned char>(ch)) && ch != '_') {
                                        validKey = false;
                                        break;
                                    }
                                }
                                if (validKey) { valEnd = j; break; }
                            }
                        }
                        ++j;
                    }
                } else {
                    size_t j = valStart;
                    while (j < len && !std::isspace(static_cast<unsigned char>(clean[j])) && clean[j] != '<') ++j;
                    valEnd = j;
                }

                applyOpcode(key, clean.substr(valStart, valEnd - valStart));
                i = valEnd;
            }
        };

        std::istringstream iss(text);
        std::string line;
        while (std::getline(iss, line)) {
            parseTokenLine(line);
        }
        flushRegion();
        return regions;
    }

private:
    std::vector<SampleZone> zones;
};

} // namespace up94
