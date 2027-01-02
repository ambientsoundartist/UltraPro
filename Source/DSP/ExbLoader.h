#pragma once

#include "MultiSample.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace up94 {

struct ExbPresetInfo {
    int index = 0;          // 0-based preset ID from E5P1 header
    std::string name;
    int voiceCount = 0;
    int totalZones = 0;
};

namespace exb_detail {

inline uint16_t readBE16(const uint8_t* p) noexcept {
    return static_cast<uint16_t>((uint16_t(p[0]) << 8) | uint16_t(p[1]));
}

inline uint32_t readBE32(const uint8_t* p) noexcept {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) |
           (uint32_t(p[2]) << 8)  |  uint32_t(p[3]);
}

inline uint32_t readLE32(const uint8_t* p) noexcept {
    return  uint32_t(p[0])        | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

inline int16_t readLE16s(const uint8_t* p) noexcept {
    return static_cast<int16_t>(uint16_t(p[0]) | (uint16_t(p[1]) << 8));
}

inline float readLEF32(const uint8_t* p) noexcept {
    const uint32_t bits = readLE32(p);
    float val = 0.0f;
    std::memcpy(&val, &bits, sizeof(float));
    return val;
}

inline bool matchTag(const uint8_t* p, const char tag[4]) noexcept {
    return p[0] == uint8_t(tag[0]) && p[1] == uint8_t(tag[1]) &&
           p[2] == uint8_t(tag[2]) && p[3] == uint8_t(tag[3]);
}

// Advance past an IFF chunk, supporting both standard 2-byte-aligned IFF padding
// and unpadded odd-sized chunks (used by E-mu 2006 banks like Platinum 88.exb).
inline size_t nextChunkOffset(const uint8_t* base, size_t limit, size_t pos, uint32_t csz) noexcept {
    const size_t noPad = pos + 8 + static_cast<size_t>(csz);
    if ((csz & 1u) == 0u || noPad >= limit)
        return noPad;
    if (noPad + 4 <= limit && base[noPad] == 0x00)
        return noPad + 1;
    return noPad;
}

inline std::string decodeUtf16LE(const uint8_t* p, size_t maxBytes) {
    std::string out;
    out.reserve(maxBytes / 2);
    for (size_t i = 0; i + 1 < maxBytes; i += 2) {
        const uint16_t ch = uint16_t(p[i]) | (uint16_t(p[i + 1]) << 8);
        if (ch == 0) break;
        if (ch >= 32 && ch < 127)
            out.push_back(static_cast<char>(ch));
        else if (ch >= 0x80)
            out.push_back(' ');
    }
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out;
}

inline bool readFileBytes(const std::filesystem::path& path, std::vector<uint8_t>& out) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) return false;
    const std::streamsize sz = ifs.tellg();
    if (sz < 12) return false;
    ifs.seekg(0, std::ios::beg);
    out.resize(static_cast<size_t>(sz));
    return static_cast<bool>(ifs.read(reinterpret_cast<char*>(out.data()), sz));
}

// Parse trailing note name such as "MiniSaw24F#2" -> MIDI 53 (or C3 = 48 in E-mu naming).
// Returns -1 if no valid trailing note pattern is found.
inline int parseTrailingNoteName(const std::string& name) noexcept {
    if (name.size() < 2) return -1;
    size_t i = name.size();
    // Parse octave digits (possibly negative like "-1")
    while (i > 0 && std::isdigit(static_cast<unsigned char>(name[i - 1]))) --i;
    if (i == name.size() || i == 0) return -1;
    size_t octStart = i;
    if (i > 0 && name[i - 1] == '-') {
        octStart = i - 1;
        --i;
    }
    if (i == 0) return -1;

    // Optional accidental (# or b)
    int accidental = 0;
    if (name[i - 1] == '#') { accidental = 1; --i; }
    else if (name[i - 1] == 'b') { accidental = -1; --i; }
    if (i == 0) return -1;

    const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(name[i - 1])));
    int semitone = -1;
    switch (letter) {
        case 'C': semitone = 0; break;
        case 'D': semitone = 2; break;
        case 'E': semitone = 4; break;
        case 'F': semitone = 5; break;
        case 'G': semitone = 7; break;
        case 'A': semitone = 9; break;
        case 'B': semitone = 11; break;
        default: return -1;
    }
    int octave = 0;
    try {
        octave = std::stoi(name.substr(octStart));
    } catch (...) {
        return -1;
    }
    // Use MIDI standard C4 = 60 convention (octave + 1) * 12 + semitone + accidental
    const int midi = (octave + 1) * 12 + semitone + accidental;
    if (midi < 0 || midi > 127) return -1;
    return midi;
}

// Fast autocorrelation fundamental pitch detector (25 Hz .. 2000 Hz).
// Returns detected MIDI note (floating point, e.g. 52.9) or -1.0 if silent/unpitched.
inline double detectPitchMidi(const std::vector<float>& pcm, double sampleRate) noexcept {
    if (pcm.size() < 2048 || sampleRate <= 8000.0) return -1.0;

    const size_t segLen = std::min<size_t>(pcm.size(), 8192);
    const size_t start = (pcm.size() > segLen) ? (pcm.size() - segLen) / 2 : 0;

    double mean = 0.0;
    for (size_t i = 0; i < segLen; ++i)
        mean += static_cast<double>(pcm[start + i]);
    mean /= static_cast<double>(segLen);

    double energy = 0.0;
    for (size_t i = 0; i < segLen; ++i) {
        const double v = static_cast<double>(pcm[start + i]) - mean;
        energy += v * v;
    }
    if (energy < 1e-4) return -1.0;

    const int minLag = std::max(8, static_cast<int>(sampleRate / 2000.0));
    const int maxLag = std::min(static_cast<int>(segLen / 2), static_cast<int>(sampleRate / 25.0));
    if (maxLag <= minLag + 2) return -1.0;

    const size_t N = segLen / 2;
    auto acAt = [&](int lag) noexcept -> double {
        double acc = 0.0;
        const size_t uLag = static_cast<size_t>(lag);
        for (size_t i = 0; i < N; ++i) {
            const double a = static_cast<double>(pcm[start + i]) - mean;
            const double b = static_cast<double>(pcm[start + i + uLag]) - mean;
            acc += a * b;
        }
        return acc;
    };

    // Compute autocorrelation curve after skipping lag-0 lobe
    std::vector<double> ac(static_cast<size_t>(maxLag + 1), 0.0);
    double globalMax = 0.0;
    int firstValid = maxLag;
    bool dipped = false;
    for (int lag = 1; lag <= maxLag; ++lag) {
        const double v = acAt(lag);
        ac[static_cast<size_t>(lag)] = v;
        if (!dipped && v <= 0.0) {
            dipped = true;
            firstValid = std::max(minLag, lag);
        }
        if (dipped && lag >= firstValid && v > globalMax)
            globalMax = v;
    }
    if (!dipped || globalMax <= 0.0) return -1.0;

    // Pick the FIRST local peak >= 88% of globalMax (avoids octave/sub-harmonic jumps)
    const double thresh = 0.88 * globalMax;
    int bestLag = -1;
    double bestVal = 0.0;
    for (int lag = firstValid + 1; lag < maxLag; ++lag) {
        const double v = ac[static_cast<size_t>(lag)];
        if (v >= thresh && v >= ac[static_cast<size_t>(lag - 1)] && v >= ac[static_cast<size_t>(lag + 1)]) {
            bestLag = lag;
            bestVal = v;
            break;
        }
    }
    if (bestLag <= minLag || bestVal <= 0.0) return -1.0;

    // Parabolic refinement around bestLag for sub-sample accuracy
    const double y0 = acAt(bestLag - 1);
    const double y1 = bestVal;
    const double y2 = acAt(bestLag + 1);
    const double denom = (y0 - 2.0 * y1 + y2);
    double exactLag = static_cast<double>(bestLag);
    if (std::fabs(denom) > 1e-9) {
        const double shift = 0.5 * (y0 - y2) / denom;
        if (shift > -0.5 && shift < 0.5)
            exactLag += shift;
    }
    const double freq = sampleRate / exactLag;
    if (freq < 20.0 || freq > 4500.0) return -1.0;
    return 69.0 + 12.0 * std::log2(freq / 440.0);
}

// Parse trailing integer ID from an .ebl filename (e.g., "Mini MoogSL004.ebl" -> 4).
inline int extractEblIndex(const std::filesystem::path& p) noexcept {
    const std::string stem = p.stem().string();
    size_t i = stem.size();
    while (i > 0 && std::isdigit(static_cast<unsigned char>(stem[i - 1]))) --i;
    if (i == stem.size()) return -1;
    try {
        return std::stoi(stem.substr(i));
    } catch (...) {
        return -1;
    }
}

struct ExbZoneRaw {
    uint16_t sampleId = 0;
    int rootKey = 60;
    int loKey = 0;
    int hiKey = 127;
    int loVel = 0;
    int hiVel = 127;
};

struct ExbVoiceRaw {
    std::vector<ExbZoneRaw> zones;
};

inline std::vector<ExbVoiceRaw> parsePresetVoices(const uint8_t* body, size_t bodySize) {
    std::vector<ExbVoiceRaw> voices;
    size_t p = 2; // skip 2-byte preset index prefix
    while (p + 8 <= bodySize) {
        const uint8_t* cid = body + p;
        const uint32_t csz = readBE32(body + p + 4);
        const size_t next = nextChunkOffset(body, bodySize, p, csz);
        if (p + 8 + csz > bodySize) break;

        if (matchTag(cid, "LIST") && csz >= 4 && matchTag(body + p + 8, "E5VL")) {
            size_t vp = p + 12;
            const size_t vEnd = p + 8 + csz;
            while (vp + 8 <= vEnd) {
                const uint8_t* vcid = body + vp;
                const uint32_t vsz = readBE32(body + vp + 4);
                const size_t vNext = nextChunkOffset(body, vEnd, vp, vsz);
                if (vp + 8 + vsz > vEnd) break;

                if (matchTag(vcid, "E5V1")) {
                    ExbVoiceRaw voice;
                    int vLoKey = 0, vHiKey = 127, vLoVel = 0, vHiVel = 127;
                    size_t wp = vp + 8;
                    const size_t wEnd = vp + 8 + vsz;
                    while (wp + 8 <= wEnd) {
                        const uint8_t* wcid = body + wp;
                        const uint32_t wsz = readBE32(body + wp + 4);
                        const size_t wNext = nextChunkOffset(body, wEnd, wp, wsz);
                        if (wp + 8 + wsz > wEnd) break;

                        if (matchTag(wcid, "LIST") && wsz >= 36 && matchTag(body + wp + 8, "TWL ")) {
                            // Voice-level key/velocity window (used by JD800 & other 1-zone-per-voice banks)
                            const uint8_t* wb = body + wp + 8;
                            vLoKey = std::clamp<int>(wb[16], 0, 127);
                            vHiKey = std::clamp<int>(wb[19], 0, 127);
                            vLoVel = std::clamp<int>(wb[32], 0, 127);
                            vHiVel = std::clamp<int>(wb[35], 0, 127);
                            if (vLoKey > vHiKey) std::swap(vLoKey, vHiKey);
                            if (vLoVel > vHiVel) std::swap(vLoVel, vHiVel);
                        } else if (matchTag(wcid, "LIST") && wsz >= 4 && matchTag(body + wp + 8, "E5ZL")) {
                            size_t zp = wp + 12;
                            const size_t zEnd = wp + 8 + wsz;
                            while (zp + 8 <= zEnd) {
                                const uint8_t* zcid = body + zp;
                                const uint32_t zsz = readBE32(body + zp + 4);
                                const size_t zNext = nextChunkOffset(body, zEnd, zp, zsz);
                                if (zp + 8 + zsz > zEnd) break;

                                const uint8_t* zb = body + zp + 8;
                                if (matchTag(zcid, "Zhdr") && zsz >= 12) {
                                    ExbZoneRaw zr;
                                    zr.sampleId = readBE16(zb + 4);
                                    zr.rootKey = std::clamp<int>(zb[10], 0, 127);
                                    voice.zones.push_back(zr);
                                } else if (matchTag(zcid, "LIST") && zsz >= 36 &&
                                           matchTag(zb, "TWL ") && !voice.zones.empty()) {
                                    ExbZoneRaw& zr = voice.zones.back();
                                    zr.loKey = std::clamp<int>(zb[16], 0, 127);
                                    zr.hiKey = std::clamp<int>(zb[19], 0, 127);
                                    zr.loVel = std::clamp<int>(zb[32], 0, 127);
                                    zr.hiVel = std::clamp<int>(zb[35], 0, 127);
                                    if (zr.loKey > zr.hiKey) std::swap(zr.loKey, zr.hiKey);
                                    if (zr.loVel > zr.hiVel) std::swap(zr.loVel, zr.hiVel);
                                }
                                zp = zNext;
                            }
                        }
                        wp = wNext;
                    }
                    // Apply voice-level TWL window when tighter than zone-level default (0..127)
                    for (auto& zr : voice.zones) {
                        zr.loKey = std::max(zr.loKey, vLoKey);
                        zr.hiKey = std::min(zr.hiKey, vHiKey);
                        zr.loVel = std::max(zr.loVel, vLoVel);
                        zr.hiVel = std::min(zr.hiVel, vHiVel);
                        if (zr.loKey > zr.hiKey) { zr.loKey = vLoKey; zr.hiKey = vHiKey; }
                        if (zr.loVel > zr.hiVel) { zr.loVel = vLoVel; zr.hiVel = vHiVel; }
                    }
                    if (!voice.zones.empty())
                        voices.push_back(std::move(voice));
                }
                vp = vNext;
            }
        }
        p = next;
    }
    return voices;
}

inline std::string parsePresetName(const uint8_t* body, size_t bodySize) {
    if (bodySize >= 78 && matchTag(body + 2, "Phdr"))
        return decodeUtf16LE(body + 14, std::min<size_t>(64, bodySize - 14));
    return "Preset";
}

} // namespace exb_detail

// Quickly enumerate all E5P1 presets inside an Emulator X .exb bank.
inline std::vector<ExbPresetInfo> scanExbPresets(const std::string& exbPath) {
    std::vector<ExbPresetInfo> out;
    std::vector<uint8_t> data;
    if (!exb_detail::readFileBytes(exbPath, data)) return out;
    if (data.size() < 12 || !exb_detail::matchTag(data.data(), "FORM") ||
        !exb_detail::matchTag(data.data() + 8, "E5B0"))
        return out;

    size_t pos = 12;
    while (pos + 8 <= data.size()) {
        const uint8_t* cid = data.data() + pos;
        const uint32_t csz = exb_detail::readBE32(data.data() + pos + 4);
        const size_t next = exb_detail::nextChunkOffset(data.data(), data.size(), pos, csz);
        if (pos + 8 + csz > data.size()) break;

        if (exb_detail::matchTag(cid, "E5P1") && csz >= 80) {
            const uint8_t* body = data.data() + pos + 8;
            ExbPresetInfo info;
            info.index = static_cast<int>(exb_detail::readBE16(body));
            info.name = exb_detail::parsePresetName(body, csz);
            const auto voices = exb_detail::parsePresetVoices(body, csz);
            info.voiceCount = static_cast<int>(voices.size());
            for (const auto& v : voices)
                info.totalZones += static_cast<int>(v.zones.size());
            out.push_back(std::move(info));
        }
        pos = next;
    }
    return out;
}

namespace exb_detail {

inline bool decodeE5S1Chunk(const uint8_t* rawBody,
                            size_t csz,
                            std::vector<float>& outL,
                            std::vector<float>& outR,
                            double& outSampleRate,
                            SampleLoopInfo& outLoop,
                            std::string& outSampleName) {
    if (csz <= 190) return false;
    // E5S1 has a 2-byte prefix before header fields & offsets
    const uint8_t* h = rawBody + 2;
    const size_t hSize = csz - 2;

    outSampleName = decodeUtf16LE(h + 0x04, 64);
    const uint32_t startL = readLE32(h + 0x48);
    const uint32_t startR = readLE32(h + 0x4C);
    const uint32_t endL   = readLE32(h + 0x50);
    const uint32_t endR   = readLE32(h + 0x54);
    const uint32_t lpStL  = readLE32(h + 0x58);
    const uint32_t lpEndL = readLE32(h + 0x60);
    const uint32_t sr     = readLE32(h + 0x68);
    const uint8_t bps     = h[0x73];

    if (sr >= 4000 && sr <= 384000)
        outSampleRate = static_cast<double>(sr);
    if ((bps != 4 && bps != 2) || startL >= endL || endL > hSize)
        return false;

    auto decodeChan = [&](uint32_t sOff, uint32_t eOff, std::vector<float>& dst) {
        if (sOff >= eOff || eOff > hSize) return false;
        const size_t bytes = static_cast<size_t>(eOff - sOff);
        const size_t n = bytes / bps;
        if (n == 0) return false;
        dst.resize(n);
        const uint8_t* ptr = h + sOff;
        if (bps == 4) {
            for (size_t i = 0; i < n; ++i) {
                float v = readLEF32(ptr + i * 4);
                if (!std::isfinite(v)) v = 0.0f;
                dst[i] = std::clamp(v, -2.0f, 2.0f);
            }
        } else {
            constexpr float inv = 1.0f / 32768.0f;
            for (size_t i = 0; i < n; ++i)
                dst[i] = static_cast<float>(readLE16s(ptr + i * 2)) * inv;
        }
        return true;
    };

    if (!decodeChan(startL, endL, outL))
        return false;

    // Stereo if R points to a distinct PCM region
    if (startR != startL && endR > startR && endR <= hSize)
        decodeChan(startR, endR, outR);

    // Embedded loop bounds (relative to startL, in samples)
    if (lpStL >= startL && lpEndL > lpStL && lpEndL <= endL) {
        const int ls = static_cast<int>((lpStL - startL) / bps);
        const int le = static_cast<int>((lpEndL - startL) / bps);
        if (le > ls + 4 && le <= static_cast<int>(outL.size())) {
            outLoop.hasLoop = true;
            outLoop.loopStart = static_cast<size_t>(ls);
            outLoop.loopEnd = static_cast<size_t>(le);
            outLoop.loopType = 0;
            // Gentle 32-sample linear crossfade at loop end -> loop start for click-free raw playback
            const int xf = std::min(32, std::min(ls, (le - ls) / 4));
            if (xf >= 4) {
                auto xfadeChan = [&](std::vector<float>& ch) {
                    if (static_cast<int>(ch.size()) < le) return;
                    for (int i = 0; i < xf; ++i) {
                        const float alpha = static_cast<float>(i + 1) / static_cast<float>(xf);
                        const size_t tailIdx = static_cast<size_t>(le - xf + i);
                        const size_t preIdx  = static_cast<size_t>(ls - xf + i);
                        ch[tailIdx] = ch[tailIdx] * (1.0f - alpha) + ch[preIdx] * alpha;
                    }
                };
                xfadeChan(outL);
                if (!outR.empty()) xfadeChan(outR);
            }
        }
    }
    return true;
}

struct EblSource {
    std::filesystem::path path;
    uint64_t chunkOffset = 0; // offset to 'E5S1' tag inside combined archive
    uint32_t chunkSize = 0;   // payload size of E5S1 chunk
    bool isArchive = false;
};

// If the .ebl file is a combined FORM/E5B0 archive with a TOC2 table (e.g. Sound Central banks
// like Mo Phatt.ebl), index all embedded E5S1 sample entries without reading the full PCM body.
inline bool indexCombinedEblArchive(const std::filesystem::path& eblPath,
                                    std::map<int, EblSource>& outMap) {
    std::ifstream ifs(eblPath, std::ios::binary);
    if (!ifs.is_open()) return false;
    uint8_t hdr[20]{};
    if (!ifs.read(reinterpret_cast<char*>(hdr), 20)) return false;
    if (!matchTag(hdr, "FORM") || !matchTag(hdr + 8, "E5B0") || !matchTag(hdr + 12, "TOC2"))
        return false;

    const uint32_t tocSize = readBE32(hdr + 16);
    if (tocSize < 78 || tocSize > 16u * 1024u * 1024u)
        return false;

    std::vector<uint8_t> toc(tocSize);
    if (!ifs.read(reinterpret_cast<char*>(toc.data()), static_cast<std::streamsize>(tocSize)))
        return false;

    int added = 0;
    for (size_t p = 0; p + 78 <= toc.size(); p += 78) {
        if (!matchTag(toc.data() + p, "E5S1")) continue;
        const uint32_t sz = readBE32(toc.data() + p + 4);
        const uint32_t off = readBE32(toc.data() + p + 8);
        const int sid = static_cast<int>(readBE16(toc.data() + p + 12));
        if (sid >= 0 && sz > 190) {
            EblSource src;
            src.path = eblPath;
            src.chunkOffset = static_cast<uint64_t>(off);
            src.chunkSize = sz;
            src.isArchive = true;
            outMap[sid] = std::move(src);
            ++added;
        }
    }
    return added > 0;
}

inline bool loadEblFromArchive(const EblSource& src,
                               std::vector<float>& outL,
                               std::vector<float>& outR,
                               double& outSampleRate,
                               SampleLoopInfo& outLoop,
                               std::string& outSampleName) {
    outL.clear();
    outR.clear();
    outSampleRate = 48000.0;
    outLoop = SampleLoopInfo{};
    outSampleName.clear();

    std::ifstream ifs(src.path, std::ios::binary);
    if (!ifs.is_open()) return false;
    ifs.seekg(static_cast<std::streamoff>(src.chunkOffset), std::ios::beg);
    uint8_t chdr[8]{};
    if (!ifs.read(reinterpret_cast<char*>(chdr), 8)) return false;
    if (!matchTag(chdr, "E5S1")) return false;
    const uint32_t actualSz = readBE32(chdr + 4);
    if (actualSz <= 190 || actualSz > 256u * 1024u * 1024u) return false;
    std::vector<uint8_t> body(actualSz);
    if (!ifs.read(reinterpret_cast<char*>(body.data()), static_cast<std::streamsize>(actualSz)))
        return false;
    return decodeE5S1Chunk(body.data(), body.size(), outL, outR, outSampleRate, outLoop, outSampleName);
}

} // namespace exb_detail

// Decode a single Emulator X SamplePool .ebl file (FORM/E5B0 -> E5S1).
// Supports 32-bit IEEE float (bps=4) and 16-bit signed PCM (bps=2), mono or stereo.
inline bool loadEblFile(const std::string& eblPath,
                        std::vector<float>& outL,
                        std::vector<float>& outR,
                        double& outSampleRate,
                        SampleLoopInfo& outLoop,
                        std::string& outSampleName) {
    outL.clear();
    outR.clear();
    outSampleRate = 48000.0;
    outLoop = SampleLoopInfo{};
    outSampleName.clear();

    std::vector<uint8_t> data;
    if (!exb_detail::readFileBytes(eblPath, data)) return false;
    if (data.size() < 12 || !exb_detail::matchTag(data.data(), "FORM") ||
        !exb_detail::matchTag(data.data() + 8, "E5B0"))
        return false;

    size_t pos = 12;
    while (pos + 8 <= data.size()) {
        const uint8_t* cid = data.data() + pos;
        const uint32_t csz = exb_detail::readBE32(data.data() + pos + 4);
        const size_t next = exb_detail::nextChunkOffset(data.data(), data.size(), pos, csz);
        if (pos + 8 + csz > data.size()) break;

        if (exb_detail::matchTag(cid, "E5S1") && csz > 190) {
            return exb_detail::decodeE5S1Chunk(data.data() + pos + 8, csz,
                                               outL, outR, outSampleRate, outLoop, outSampleName);
        }
        pos = next;
    }
    return false;
}

// Load a preset from an Emulator X .exb bank and its companion SamplePool/*.ebl folder.
// If autoPitchRemap is true, detects each sample's fundamental pitch (falling back to
// trailing note name in the EBL sample name) and updates zone.rootMidiNote so every
// key plays cleanly in tune across the keyboard.
inline bool loadExbPreset(const std::string& exbPath,
                          int presetIndex,
                          bool autoPitchRemap,
                          MultiSample& outMs,
                          SampleLoopInfo& outFirstLoop,
                          std::string& outPresetName,
                          std::string& outError) {
    outMs.clear();
    outFirstLoop = SampleLoopInfo{};
    outPresetName.clear();
    outError.clear();

    const std::filesystem::path exbFsPath(exbPath);
    const std::filesystem::path poolDir = exbFsPath.parent_path() / "SamplePool";
    if (!std::filesystem::exists(poolDir) || !std::filesystem::is_directory(poolDir)) {
        outError = "SamplePool folder not found next to .exb file.";
        return false;
    }

    // Index all .ebl files inside SamplePool:
    // - Individual SL###.ebl files indexed by trailing numeric ID
    // - Combined FORM/E5B0/TOC2 archive .ebl files (e.g. Mo Phatt.ebl) indexed by TOC2 sample ID
    std::map<int, exb_detail::EblSource> eblMap;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(poolDir, ec)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".ebl") {
            const int idx = exb_detail::extractEblIndex(entry.path());
            if (idx >= 0) {
                exb_detail::EblSource src;
                src.path = entry.path();
                src.isArchive = false;
                eblMap[idx] = std::move(src);
            } else {
                exb_detail::indexCombinedEblArchive(entry.path(), eblMap);
            }
        }
    }
    if (eblMap.empty()) {
        outError = "No .ebl files found inside SamplePool.";
        return false;
    }

    std::vector<uint8_t> data;
    if (!exb_detail::readFileBytes(exbFsPath, data) || data.size() < 12 ||
        !exb_detail::matchTag(data.data(), "FORM") ||
        !exb_detail::matchTag(data.data() + 8, "E5B0")) {
        outError = "Invalid or unreadable .exb (E5B0) file.";
        return false;
    }

    // Parse BOTH the target E5P1 preset AND all top-level E5SL sample-link indirection entries
    // (Zhdr sampleId -> actual SamplePool/*SL###.ebl numeric ID).
    std::vector<exb_detail::ExbVoiceRaw> chosenVoices;
    std::map<int, int> e5slMap;
    size_t pos = 12;
    while (pos + 8 <= data.size()) {
        const uint8_t* cid = data.data() + pos;
        const uint32_t csz = exb_detail::readBE32(data.data() + pos + 4);
        const size_t next = exb_detail::nextChunkOffset(data.data(), data.size(), pos, csz);
        if (pos + 8 + csz > data.size()) break;

        if (exb_detail::matchTag(cid, "E5SL") && csz >= 6) {
            const uint8_t* body = data.data() + pos + 8;
            const int sid = static_cast<int>(exb_detail::readBE16(body));
            const int eblId = static_cast<int>(exb_detail::readBE32(body + 2));
            e5slMap[sid] = eblId;
        } else if (exb_detail::matchTag(cid, "E5P1") && csz >= 80) {
            const uint8_t* body = data.data() + pos + 8;
            const int idx = static_cast<int>(exb_detail::readBE16(body));
            if (idx == presetIndex) {
                outPresetName = exb_detail::parsePresetName(body, csz);
                chosenVoices = exb_detail::parsePresetVoices(body, csz);
            }
        }
        pos = next;
    }

    if (chosenVoices.empty()) {
        outError = "Selected preset has no playable zones.";
        return false;
    }

    struct CachedEbl {
        std::vector<float> L;
        std::vector<float> R;
        double sr = 48000.0;
        SampleLoopInfo loop{};
        std::string name;
        double detectedMidi = -1.0;
    };
    std::map<int, std::shared_ptr<CachedEbl>> cache;

    // Collect zones across unique (loKey, hiKey, loVel, hiVel) voice regions.
    // This seamlessly supports:
    //  - 1-voice multisamples (Mini Moog Saw)
    //  - 1-zone-per-voice key-splits (JD800, Prophet 10, JX8P, P600)
    //  - Multi-velocity + key-split pianos (Studio Grand V0..V7 covering 21..108 x 1..127)
    // while skipping duplicate stacked/release voices (Mini Moog Classic V1..V3, Studio Grand V8..V15).
    std::vector<exb_detail::ExbZoneRaw> srcZones;
    std::vector<std::array<int, 4>> seenVoiceRects;
    for (const auto& v : chosenVoices) {
        if (v.zones.empty()) continue;
        int minK = 127, maxK = 0, minV = 127, maxV = 0;
        for (const auto& z : v.zones) {
            minK = std::min(minK, z.loKey);
            maxK = std::max(maxK, z.hiKey);
            minV = std::min(minV, z.loVel);
            maxV = std::max(maxV, z.hiVel);
        }
        const std::array<int, 4> rect = { minK, maxK, minV, maxV };
        bool dup = false;
        for (const auto& sr : seenVoiceRects) {
            if (sr == rect) { dup = true; break; }
        }
        if (dup) continue;
        seenVoiceRects.push_back(rect);
        srcZones.insert(srcZones.end(), v.zones.begin(), v.zones.end());
    }
    int loadedCount = 0;
    for (const auto& zr : srcZones) {
        const int rawSid = static_cast<int>(zr.sampleId);
        // Resolve through E5SL indirection table first (critical for JD800 & most E-mu banks!)
        int sid = rawSid;
        auto linkIt = e5slMap.find(rawSid);
        if (linkIt != e5slMap.end()) {
            sid = linkIt->second;
        }
        auto mapIt = eblMap.find(sid);
        if (mapIt == eblMap.end())
            continue;

        std::shared_ptr<CachedEbl> cached;
        auto cIt = cache.find(sid);
        if (cIt != cache.end()) {
            cached = cIt->second;
        } else {
            auto entry = std::make_shared<CachedEbl>();
            const bool ok = mapIt->second.isArchive
                ? exb_detail::loadEblFromArchive(mapIt->second, entry->L, entry->R,
                                                 entry->sr, entry->loop, entry->name)
                : loadEblFile(mapIt->second.path.string(), entry->L, entry->R,
                              entry->sr, entry->loop, entry->name);
            if (!ok)
                continue;
            if (autoPitchRemap) {
                entry->detectedMidi = exb_detail::detectPitchMidi(entry->L, entry->sr);
                if (entry->detectedMidi < 0.0) {
                    const int nm = exb_detail::parseTrailingNoteName(entry->name);
                    if (nm >= 0) entry->detectedMidi = static_cast<double>(nm);
                }
            }
            cache[sid] = entry;
            cached = entry;
        }

        SampleZone z;
        z.dataL = cached->L;
        z.dataR = cached->R;
        z.sampleRate = cached->sr;
        z.loop = cached->loop;
        z.loKey = zr.loKey;
        z.hiKey = zr.hiKey;
        z.loVel = zr.loVel;
        z.hiVel = zr.hiVel;
        z.name = cached->name;
        if (autoPitchRemap && cached->detectedMidi >= 0.0)
            z.rootMidiNote = std::round(cached->detectedMidi);
        else
            z.rootMidiNote = static_cast<double>(zr.rootKey);

        if (loadedCount == 0 && z.loop.hasLoop)
            outFirstLoop = z.loop;
        outMs.addZone(std::move(z));
        ++loadedCount;
    }

    if (outMs.isEmpty()) {
        outError = "None of this preset's referenced .ebl files were found in SamplePool.";
        return false;
    }
    return true;
}

} // namespace up94
