// Auto-generated clean-room Z-Plane catalog for all 289 UltraProteus filters (F000-F288)
// matching the exact order, names, categories, square/cube topologies, and documented
// frequency/axis descriptions in the 1994 E-mu UltraProteus Operation Manual (FI434 Rev. A, pp. 178-234).
// Contains NO proprietary E-mu H-chip coefficient ROM tables.

#include "ZPlaneFilter.h"
#include <vector>
#include <cmath>
#include <algorithm>

namespace up94 {
namespace {

enum class Arch : uint8_t {
    CombSweep,
    ComplexBandAid,
    ComplexBell,
    ComplexBend,
    ComplexBrass,
    ComplexChord,
    ComplexHPLP,
    ComplexNotch,
    ComplexShifter,
    ComplexSpeaker,
    ComplexWah,
    ComplexWidth,
    DistortionAllPole,
    DistortionAllPole2,
    DistortionAp,
    DistortionFeedback,
    DistortionPoleCross,
    DistortionTubeJam,
    EqBass,
    EqBassBoost,
    EqHiHat,
    EqKick,
    EqSnare,
    FlangeBright,
    FlangeF001,
    FlangeF003,
    FlangeOctave,
    FlangePeakNotch,
    FlangeRatio161,
    FlangeReveal,
    HarmonicPeaks,
    HarmonicPhaser,
    HarmonicShifter,
    HarmonicWideBand,
    HeadPan1,
    HeadPan2,
    HighpassSweep,
    InstBreath,
    InstChime,
    InstClarinet,
    InstClav,
    InstCymbal,
    InstGuitar,
    InstMellotron,
    InstNoise,
    InstPercussion,
    InstPiano,
    InstString,
    InstSwell,
    InstWind,
    Lowpass2Pole,
    Lowpass2to4Pole,
    Lowpass4Pole,
    LowpassBrickwall,
    LowpassGentle,
    MiscAnalog,
    MiscArpeggio,
    MiscCableRing,
    MiscClang,
    MiscHeavy,
    MiscInvisible,
    MiscNoiz,
    MiscSnake,
    MiscSpectra,
    MiscWater,
    MiscWineGlass,
    NullBypass,
    OddEvenMorph,
    OmniMetric,
    ParaTrack1Band,
    ParaTrackMulti,
    ParavowelAE,
    ParavowelAELP,
    ParavowelAO,
    ParavowelAOLP,
    ParavowelAU,
    ParavowelEO,
    ParavowelEOAE,
    ParavowelUO,
    TrackingChord,
    TrackingFifths,
    TrackingHarm,
    TrackingLP,
    TrackingPeak,
    VarSlopeLP,
    VariPole1to7,
    VariPole2,
    VariPole4,
    VariPole6,
    VariPoleMulti,
    VocalRoar,
    VocalSweep,
    VowelShaperA,
    VowelShaperO,
    VowelShaperU,
    VowelSpace2,
    VowelSpace3,
    VowelSpaceCube
};

struct FilterSpec {
    const char* name;
    const char* category;
    const char* code;
    CubeTopology topology;
    Arch arch;
    float f0, f1, f2, f3;
    float seedA, seedB, seedC;
    float distDrive;
};

const FilterSpec kCatalog289[289] = {
    { "F000 Null Filter", "Flanger", "F000", CubeTopology::FourFrameSquare, Arch::NullBypass, 0.0f, 0.0f, 0.0f, 0.0f, 0.035f, -0.090f, 0.600f, 0.00f },
    { "F001 Low Pass Flange .4", "Flanger", "F001", CubeTopology::FourFrameSquare, Arch::FlangeF001, 500.0f, 100.0f, 200.0f, 400.0f, 0.953f, 0.176f, -0.145f, 0.00f },
    { "F002 Low Pass Flange Bk .4", "Flanger", "F002", CubeTopology::FourFrameSquare, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, -0.545f, -0.631f, -0.835f, 0.00f },
    { "F003 Flange 2 .4", "Flanger", "F003", CubeTopology::FourFrameSquare, Arch::FlangeF003, 1600.0f, 10000.0f, 12800.0f, 0.0f, -0.906f, -0.145f, -0.929f, 0.00f },
    { "F004 CubeFlanger", "Flanger", "F004", CubeTopology::EightFrameCube, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, -0.529f, 0.035f, 0.027f, 0.00f },
    { "F005 Flange3.4", "Flanger", "F005", CubeTopology::FourFrameSquare, Arch::FlangeRatio161, 40.0f, 10000.0f, 40.0f, 325.0f, 0.420f, 0.984f, -0.169f, 0.00f },
    { "F006 Flange 4.4", "Flanger", "F006", CubeTopology::FourFrameSquare, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.012f, -0.475f, -0.043f, 0.00f },
    { "F007 Flange 5", "Flanger", "F007", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, -0.757f, -0.875f, 0.475f, 0.00f },
    { "F008 Flange 6.4", "Flanger", "F008", CubeTopology::FourFrameSquare, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.153f, -0.639f, 0.584f, 0.00f },
    { "F009 Flange 6R.4", "Flanger", "F009", CubeTopology::FourFrameSquare, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, -0.553f, 0.412f, 0.404f, 0.00f },
    { "F010 Flanger 7.4", "Flanger", "F010", CubeTopology::FourFrameSquare, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, 0.271f, 0.780f, 0.302f, 0.00f },
    { "F011 BriteFlnge.4", "Flanger", "F011", CubeTopology::FourFrameSquare, Arch::FlangeBright, 19500.0f, 15000.0f, 0.0f, 0.0f, -0.482f, -0.608f, -0.278f, 0.00f },
    { "F012 Flng>Flng1", "Flanger", "F012", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, 0.537f, 0.325f, -0.412f, 0.00f },
    { "F013 0>Flng2", "Flanger", "F013", CubeTopology::EightFrameCube, Arch::FlangeReveal, 0.0f, 0.0f, 0.0f, 0.0f, 0.529f, 0.169f, -0.490f, 0.00f },
    { "F014 Flng>Flng3b", "Flanger", "F014", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, -0.216f, 0.984f, 0.537f, 0.00f },
    { "F015 Flng>Flng4", "Flanger", "F015", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, -0.678f, 0.098f, -0.420f, 0.00f },
    { "F016 Flng>Flng5", "Flanger", "F016", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, -0.404f, 0.035f, 0.584f, 0.00f },
    { "F017 Flng>Flng6", "Flanger", "F017", CubeTopology::EightFrameCube, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.796f, 0.835f, -0.788f, 0.00f },
    { "F018 Flng>FlngT", "Flanger", "F018", CubeTopology::EightFrameCube, Arch::FlangeReveal, 0.0f, 0.0f, 0.0f, 0.0f, -0.114f, 0.820f, 0.780f, 0.00f },
    { "F019 Flng>FlngC", "Flanger", "F019", CubeTopology::EightFrameCube, Arch::FlangeOctave, 0.0f, 0.0f, 0.0f, 0.0f, 0.427f, 0.357f, -0.043f, 0.00f },
    { "F020 CO>FlngT", "Flanger", "F020", CubeTopology::EightFrameCube, Arch::FlangeReveal, 4950.0f, 4900.0f, 4950.0f, 4950.0f, -0.224f, 0.616f, 0.851f, 0.00f },
    { "F021 AEParLPVow", "Diphthong", "F021", CubeTopology::EightFrameCube, Arch::ParavowelAELP, 0.0f, 0.0f, 0.0f, 0.0f, 0.271f, 0.639f, 0.420f, 0.00f },
    { "F022 AEParaVowel", "Diphthong", "F022", CubeTopology::EightFrameCube, Arch::ParavowelAE, 0.0f, 0.0f, 0.0f, 0.0f, 0.718f, 0.388f, -0.012f, 0.00f },
    { "F023 AOLpParaVow", "Diphthong", "F023", CubeTopology::EightFrameCube, Arch::ParavowelAOLP, 0.0f, 0.0f, 0.0f, 0.0f, 0.467f, 0.161f, 0.827f, 0.00f },
    { "F024 AOParaVowel", "Diphthong", "F024", CubeTopology::EightFrameCube, Arch::ParavowelAO, 0.0f, 0.0f, 0.0f, 0.0f, 0.420f, -0.773f, 0.459f, 0.00f },
    { "F025 AUParaVow.4", "Diphthong", "F025", CubeTopology::EightFrameCube, Arch::ParavowelAU, 0.0f, 0.0f, 0.0f, 0.0f, -0.875f, 0.820f, 0.569f, 0.00f },
    { "F026 UOParaVow.4", "Diphthong", "F026", CubeTopology::EightFrameCube, Arch::ParavowelUO, 0.0f, 0.0f, 0.0f, 0.0f, 0.239f, -0.506f, 0.239f, 0.00f },
    { "F027 SftEOVowel4", "Diphthong", "F027", CubeTopology::EightFrameCube, Arch::ParavowelEO, 0.0f, 0.0f, 0.0f, 0.0f, -0.012f, -0.208f, -0.992f, 0.00f },
    { "F028 SoftEOAE", "Diphthong", "F028", CubeTopology::EightFrameCube, Arch::ParavowelEOAE, 0.0f, 0.0f, 0.0f, 0.0f, -0.561f, -0.482f, -0.694f, 0.00f },
    { "F029 Vocal Cube", "Diphthong", "F029", CubeTopology::EightFrameCube, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.953f, -0.945f, -0.435f, 0.00f },
    { "F030 C1-6 Harms4", "Diphthong", "F030", CubeTopology::FourFrameSquare, Arch::VocalSweep, 190.0f, 120.0f, 640.0f, 0.0f, -0.365f, -0.318f, 0.184f, 0.00f },
    { "F031 Voce.4", "Diphthong", "F031", CubeTopology::FourFrameSquare, Arch::ParavowelUO, 0.0f, 0.0f, 0.0f, 0.0f, 0.906f, 0.475f, -0.122f, 0.00f },
    { "F032 ChoralComb4", "Diphthong", "F032", CubeTopology::FourFrameSquare, Arch::FlangePeakNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.294f, 0.059f, 0.404f, 0.00f },
    { "F033 Bassutoi.4", "Diphthong", "F033", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.890f, 0.169f, -0.875f, 0.00f },
    { "F034 Be Ye.4", "Diphthong", "F034", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.388f, -0.702f, -0.278f, 0.00f },
    { "F035 Ee-Yi.4", "Diphthong", "F035", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.804f, 0.506f, 0.569f, 0.00f },
    { "F036 Ii-Yi.4", "Diphthong", "F036", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.584f, 0.075f, -0.851f, 0.00f },
    { "F037 Uhrrrah.4", "Diphthong", "F037", CubeTopology::FourFrameSquare, Arch::VocalRoar, 0.0f, 0.0f, 0.0f, 0.0f, 0.702f, -0.733f, -0.365f, 0.00f },
    { "F038 YeahYeah.4", "Diphthong", "F038", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.184f, 0.106f, 0.498f, 0.00f },
    { "F039 Vow>Vow1", "Diphthong", "F039", CubeTopology::EightFrameCube, Arch::ParavowelEO, 0.0f, 0.0f, 0.0f, 0.0f, -0.435f, 0.835f, -0.420f, 0.00f },
    { "F040 Vow>Vow2", "Diphthong", "F040", CubeTopology::EightFrameCube, Arch::ParavowelEO, 0.0f, 0.0f, 0.0f, 0.0f, 0.255f, -0.867f, 0.867f, 0.00f },
    { "F041 YahYahs.4", "Diphthong", "F041", CubeTopology::FourFrameSquare, Arch::VocalSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.137f, -0.020f, 0.427f, 0.00f },
    { "F042 YoYo.4", "Diphthong", "F042", CubeTopology::FourFrameSquare, Arch::ParavowelEO, 0.0f, 0.0f, 0.0f, 0.0f, -0.098f, 0.278f, -1.000f, 0.00f },
    { "F043 VowelSpace", "Diphthong", "F043", CubeTopology::EightFrameCube, Arch::VowelSpaceCube, 150.0f, 850.0f, 500.0f, 2500.0f, 0.961f, 0.059f, 0.051f, 0.00f },
    { "F044 BrickWaLP.4", "Standard", "F044", CubeTopology::FourFrameSquare, Arch::LowpassBrickwall, 100.0f, 3000.0f, 3000.0f, 0.0f, 0.890f, -0.216f, 0.404f, 0.00f },
    { "F045 BrickWaLP2", "Standard", "F045", CubeTopology::EightFrameCube, Arch::LowpassBrickwall, 0.0f, 0.0f, 0.0f, 0.0f, -0.882f, 0.459f, 0.804f, 0.00f },
    { "F046 MdQ 2PoleLP", "Standard", "F046", CubeTopology::EightFrameCube, Arch::Lowpass2Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.396f, -0.576f, 0.067f, 0.00f },
    { "F047 HiQ 2PoleLP", "Standard", "F047", CubeTopology::EightFrameCube, Arch::Lowpass2Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.631f, 0.937f, 0.137f, 0.00f },
    { "F048 MdQ 4PoleLP", "Standard", "F048", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.208f, -0.631f, -0.231f, 0.00f },
    { "F049 HiQ 4PoleLP", "Standard", "F049", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, 0.773f, 0.325f, 0.114f, 0.00f },
    { "F050 2poleLoQLP4", "Standard", "F050", CubeTopology::FourFrameSquare, Arch::Lowpass2Pole, 60.0f, 19500.0f, 0.0f, 0.0f, 0.333f, 0.349f, 0.255f, 0.00f },
    { "F051 4 PoleLoQ.4", "Standard", "F051", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.804f, -0.114f, 0.067f, 0.00f },
    { "F052 4PoleMidQ.4", "Standard", "F052", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, 0.898f, -0.310f, -0.976f, 0.00f },
    { "F053 2p>4p 0", "Standard", "F053", CubeTopology::EightFrameCube, Arch::Lowpass2to4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.114f, 0.412f, 0.937f, 0.00f },
    { "F054 LowPassPlus", "Standard", "F054", CubeTopology::EightFrameCube, Arch::LowpassGentle, 220.0f, 0.0f, 0.0f, 0.0f, -0.506f, 0.812f, 0.208f, 0.00f },
    { "F055 Low Past.4", "Standard", "F055", CubeTopology::FourFrameSquare, Arch::LowpassGentle, 0.0f, 0.0f, 0.0f, 0.0f, 0.027f, -0.631f, -0.271f, 0.00f },
    { "F056 APass.4", "Standard", "F056", CubeTopology::FourFrameSquare, Arch::LowpassGentle, 200.0f, 0.0f, 0.0f, 0.0f, -0.890f, -0.294f, -0.600f, 0.00f },
    { "F057 HPSweep.4", "Standard", "F057", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 2500.0f, 0.0f, 0.0f, 0.0f, 0.161f, -0.059f, 0.271f, 0.00f },
    { "F058 HiSwept1.4", "Standard", "F058", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.098f, -0.380f, 0.075f, 0.00f },
    { "F059 HghsSwpt2.4", "Standard", "F059", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.035f, 0.569f, -0.459f, 0.00f },
    { "F060 HighAccent.4", "Standard", "F060", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.420f, -0.380f, -0.600f, 0.00f },
    { "F061 HiPassSweep.4", "Standard", "F061", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 160.0f, 2500.0f, 0.0f, 0.0f, 0.122f, 0.553f, 0.733f, 0.00f },
    { "F062 Deep Combs", "Standard", "F062", CubeTopology::EightFrameCube, Arch::CombSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.733f, -0.945f, 0.137f, 0.00f },
    { "F063 One Peak", "Standard", "F063", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 220.0f, 650.0f, 880.0f, 770.0f, 0.945f, -0.216f, -0.537f, 0.00f },
    { "F064 More Peaks", "Standard", "F064", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 2000.0f, 0.0f, 0.0f, 0.0f, -0.451f, 0.529f, -0.059f, 0.00f },
    { "F065 Rev Peaks", "Standard", "F065", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 0.0f, 0.0f, 0.0f, 0.0f, -0.325f, -0.380f, -0.875f, 0.00f },
    { "F066 Notcher 2.4", "Standard", "F066", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.388f, -0.012f, -0.945f, 0.00f },
    { "F067 Ntches2Oct4", "Standard", "F067", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.647f, -0.388f, 0.004f, 0.00f },
    { "F068 Odd>+", "Standard", "F068", CubeTopology::EightFrameCube, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, 0.569f, -0.506f, 0.953f, 0.00f },
    { "F069 VarSlope.4", "Standard", "F069", CubeTopology::FourFrameSquare, Arch::VarSlopeLP, 400.0f, 0.0f, 0.0f, 0.0f, -0.529f, -0.647f, 0.529f, 0.00f },
    { "F070 BassEQ 1.4", "EQ", "F070", CubeTopology::FourFrameSquare, Arch::EqBass, 196.0f, 132.0f, 2600.0f, 0.0f, -0.035f, -0.914f, -0.404f, 0.00f },
    { "F071 B BOOST.4", "EQ", "F071", CubeTopology::FourFrameSquare, Arch::EqBassBoost, 60.0f, 320.0f, 5000.0f, 0.0f, -0.310f, -0.631f, -0.890f, 0.00f },
    { "F072 BssBOOST2.4", "EQ", "F072", CubeTopology::FourFrameSquare, Arch::EqBassBoost, 60.0f, 320.0f, 2059.0f, 60.0f, -0.082f, -0.365f, -0.937f, 0.00f },
    { "F073 BassDrumEQ", "EQ", "F073", CubeTopology::EightFrameCube, Arch::EqKick, 0.0f, 0.0f, 0.0f, 0.0f, -0.216f, 0.882f, -0.012f, 0.00f },
    { "F074 Snare LPEQ2", "EQ", "F074", CubeTopology::EightFrameCube, Arch::EqSnare, 320.0f, 640.0f, 0.0f, 0.0f, 0.224f, 0.051f, 0.216f, 0.00f },
    { "F075 HiHatLPEQ", "EQ", "F075", CubeTopology::EightFrameCube, Arch::EqHiHat, 5000.0f, 18000.0f, 0.0f, 0.0f, 0.365f, -0.137f, 0.216f, 0.00f },
    { "F076 HP LP PZ", "Complex", "F076", CubeTopology::EightFrameCube, Arch::ComplexHPLP, 0.0f, 0.0f, 0.0f, 0.0f, 0.757f, -0.380f, -0.490f, 0.00f },
    { "F077 PZ Notch", "Complex", "F077", CubeTopology::EightFrameCube, Arch::ComplexNotch, 80.0f, 10000.0f, 0.0f, 0.0f, -0.200f, 0.631f, 0.459f, 0.00f },
    { "F078 Band-aid", "Complex", "F078", CubeTopology::EightFrameCube, Arch::ComplexBandAid, 0.0f, 0.0f, 0.0f, 0.0f, -0.451f, -0.976f, 0.043f, 0.00f },
    { "F079 LowQHiQ", "Complex", "F079", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -1.000f, 0.459f, -0.867f, 0.00f },
    { "F080 Wah4Vib.4", "Complex", "F080", CubeTopology::FourFrameSquare, Arch::ComplexWah, 1200.0f, 590.0f, 0.0f, 0.0f, -0.914f, 0.937f, 0.435f, 0.00f },
    { "F081 WaWa", "Complex", "F081", CubeTopology::EightFrameCube, Arch::ComplexWah, 0.0f, 0.0f, 0.0f, 0.0f, -0.278f, 0.906f, -0.506f, 0.00f },
    { "F082 BrassRez.4", "Complex", "F082", CubeTopology::FourFrameSquare, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, 0.906f, -0.663f, -0.357f, 0.00f },
    { "F083 Clr>Oboe", "Complex", "F083", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.812f, 0.271f, -0.992f, 0.00f },
    { "F084 0>Muter", "Complex", "F084", CubeTopology::EightFrameCube, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, 1.000f, 0.914f, -0.004f, 0.00f },
    { "F085 PZ Syn Horn", "Complex", "F085", CubeTopology::EightFrameCube, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, -0.365f, 0.537f, -0.051f, 0.00f },
    { "F086 HP Brass", "Complex", "F086", CubeTopology::EightFrameCube, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, -0.984f, -0.286f, -0.553f, 0.00f },
    { "F087 BrassyBlast", "Complex", "F087", CubeTopology::EightFrameCube, Arch::ComplexBrass, 200.0f, 8000.0f, 0.0f, 0.0f, -0.506f, 0.098f, 0.702f, 0.00f },
    { "F088 BrassSwell", "Complex", "F088", CubeTopology::EightFrameCube, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, 0.929f, 0.686f, -0.937f, 0.00f },
    { "F089 BrsSwell2.4", "Complex", "F089", CubeTopology::FourFrameSquare, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, -0.106f, 0.725f, -0.129f, 0.00f },
    { "F090 LoVelTrum", "Complex", "F090", CubeTopology::EightFrameCube, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, -0.498f, 0.741f, 0.278f, 0.00f },
    { "F091 Chiffin.4", "Complex", "F091", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.600f, 0.976f, 0.082f, 0.00f },
    { "F092 ShakuFilter", "Complex", "F092", CubeTopology::EightFrameCube, Arch::ComplexShifter, 400.0f, 1600.0f, 2700.0f, 3150.0f, 0.176f, 0.200f, 0.357f, 0.00f },
    { "F093 Cym", "Complex", "F093", CubeTopology::EightFrameCube, Arch::ComplexShifter, 100.0f, 300.0f, 400.0f, 600.0f, 0.694f, 0.286f, -0.906f, 0.00f },
    { "F094 VelMarim", "Complex", "F094", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.051f, 0.106f, 0.820f, 0.00f },
    { "F095 EZ Vibez.4", "Complex", "F095", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 65.0f, 0.0f, 0.0f, 0.0f, -0.867f, 0.780f, -0.945f, 0.00f },
    { "F096 Piano 01", "Complex", "F096", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.075f, 0.271f, 0.882f, 0.00f },
    { "F097 PianoFltr4", "Complex", "F097", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, 0.914f, 0.067f, -0.655f, 0.00f },
    { "F098 EZ Rhodez4", "Complex", "F098", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 200.0f, 5000.0f, 0.0f, 0.0f, -0.020f, 0.255f, -0.749f, 0.00f },
    { "F099 MoogVocodr4", "Complex", "F099", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.710f, -0.302f, 0.631f, 0.00f },
    { "F100 MoogVocSwp", "Complex", "F100", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.145f, -0.820f, -0.655f, 0.00f },
    { "F101 StrngThing4", "Complex", "F101", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.937f, 0.137f, 0.137f, 0.00f },
    { "F102 StrSweep.4", "Complex", "F102", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.373f, 0.922f, -0.090f, 0.00f },
    { "F103 BassXpress", "Complex", "F103", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 0.0f, 0.0f, 0.0f, 0.0f, -0.059f, 0.820f, -0.851f, 0.00f },
    { "F104 Qbase.4", "Complex", "F104", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.184f, 0.953f, 0.153f, 0.00f },
    { "F105 AcGtrRs.4", "Complex", "F105", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 1.000f, 0.906f, -0.396f, 0.00f },
    { "F106 Tube Sust.4", "Complex", "F106", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.898f, -0.145f, -0.231f, 0.00f },
    { "F107 GtrSkwk", "Complex", "F107", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.584f, 0.969f, 0.686f, 0.00f },
    { "F108 GuitXpress", "Complex", "F108", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 0.0f, 0.0f, 0.0f, 0.0f, 0.757f, 0.506f, 0.043f, 0.00f },
    { "F109 FG MajTrans4", "Complex", "F109", CubeTopology::FourFrameSquare, Arch::ComplexChord, 0.0f, 0.0f, 0.0f, 0.0f, 0.357f, 0.537f, -0.239f, 0.00f },
    { "F110 Tam", "Complex", "F110", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.020f, -0.239f, 0.341f, 0.00f },
    { "F111 HOTwell.4", "Complex", "F111", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.702f, 0.741f, 0.278f, 0.00f },
    { "F112 Bell.Waha", "Complex", "F112", CubeTopology::EightFrameCube, Arch::ComplexWah, 0.0f, 0.0f, 0.0f, 0.0f, 0.576f, -0.020f, 0.027f, 0.00f },
    { "F113 Belwahb", "Complex", "F113", CubeTopology::EightFrameCube, Arch::ComplexWah, 0.0f, 0.0f, 0.0f, 0.0f, 0.663f, 0.192f, -0.396f, 0.00f },
    { "F114 0>Bell-", "Complex", "F114", CubeTopology::EightFrameCube, Arch::ComplexBell, 0.0f, 0.0f, 0.0f, 0.0f, 0.420f, -0.820f, 0.412f, 0.00f },
    { "F115 0>Bell+", "Complex", "F115", CubeTopology::EightFrameCube, Arch::ComplexBell, 0.0f, 0.0f, 0.0f, 0.0f, -0.380f, 0.663f, -0.506f, 0.00f },
    { "F116 Bel>Crs>Bel", "Complex", "F116", CubeTopology::EightFrameCube, Arch::ComplexBell, 0.0f, 0.0f, 0.0f, 0.0f, 0.443f, -0.161f, 0.263f, 0.00f },
    { "F117 Chrs>Flng1", "Complex", "F117", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.773f, 0.459f, -0.898f, 0.00f },
    { "F118 Chrs>Flng2", "Complex", "F118", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -1.000f, 0.553f, -0.741f, 0.00f },
    { "F119 Ev/OdNtch.4", "Complex", "F119", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 800.0f, 2400.0f, 0.0f, 0.0f, 0.867f, -0.341f, 0.718f, 0.00f },
    { "F120 Odd/EvnNtch", "Complex", "F120", CubeTopology::EightFrameCube, Arch::ComplexNotch, 75.0f, 50.0f, 0.0f, 0.0f, 0.616f, 0.639f, 0.639f, 0.00f },
    { "F121 NotchPkSwp4", "Complex", "F121", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 0.0f, 0.0f, 0.0f, 0.0f, -0.200f, 0.859f, -0.208f, 0.00f },
    { "F122 1.5/3KNBPR4", "Complex", "F122", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.404f, 0.098f, 0.953f, 0.00f },
    { "F123 Swingshift", "Complex", "F123", CubeTopology::EightFrameCube, Arch::ComplexShifter, 349.0f, 494.0f, 698.0f, 988.0f, -0.631f, 0.976f, -0.404f, 0.00f },
    { "F124 500up.4", "Complex", "F124", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 500.0f, 0.0f, 0.0f, 0.0f, 0.647f, 0.224f, -0.576f, 0.00f },
    { "F125 C1Harmonic5oct.8R", "Complex", "F125", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.686f, 0.176f, 0.263f, 0.00f },
    { "F126 Odd>Even", "Complex", "F126", CubeTopology::EightFrameCube, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, -0.922f, -0.773f, -0.498f, 0.00f },
    { "F127 0>Shp1", "Complex", "F127", CubeTopology::EightFrameCube, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.098f, -0.294f, -0.373f, 0.00f },
    { "F128 0>Shp2", "Complex", "F128", CubeTopology::EightFrameCube, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.341f, 0.929f, -0.922f, 0.00f },
    { "F129 0>Shp3", "Complex", "F129", CubeTopology::EightFrameCube, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, 0.459f, -0.992f, -0.404f, 0.00f },
    { "F130 Shp>Shp1", "Complex", "F130", CubeTopology::EightFrameCube, Arch::HighpassSweep, 66.0f, 66.0f, 0.0f, 0.0f, 0.576f, -0.216f, -0.200f, 0.00f },
    { "F131 Lpeq Vel", "Complex", "F131", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.333f, -0.718f, -0.357f, 0.00f },
    { "F132 CleanSweep4", "Complex", "F132", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.247f, 0.514f, -0.325f, 0.00f },
    { "F133 PowerSweeps", "Complex", "F133", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.922f, 0.004f, 0.780f, 0.00f },
    { "F134 TSweep.4", "Complex", "F134", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.725f, -0.490f, 0.537f, 0.00f },
    { "F135 SweepHiQ1.4", "Complex", "F135", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 150.0f, 430.0f, 870.0f, 1500.0f, -0.867f, 0.404f, 0.686f, 0.00f },
    { "F136 V>FcQuad.4", "Complex", "F136", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 320.0f, 0.0f, 0.0f, 0.0f, -0.051f, -0.075f, -0.075f, 0.00f },
    { "F137 Nexus.4", "Complex", "F137", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.373f, 0.937f, 0.318f, 0.00f },
    { "F138 Krators.4", "Complex", "F138", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.059f, 0.624f, -0.302f, 0.00f },
    { "F139 Harmonix.4", "Complex", "F139", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.012f, 0.435f, -0.443f, 0.00f },
    { "F140 GreenWorld4", "Complex", "F140", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.906f, -0.945f, 0.129f, 0.00f },
    { "F141 Comb/Swap.4", "Complex", "F141", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 160.0f, 10000.0f, 0.0f, 0.0f, 0.976f, -0.529f, -0.412f, 0.00f },
    { "F142 Comb/HP.4", "Complex", "F142", CubeTopology::FourFrameSquare, Arch::ComplexNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.616f, -0.859f, -0.694f, 0.00f },
    { "F143 Swirly", "Complex", "F143", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.200f, -0.961f, -0.051f, 0.00f },
    { "F144 Cavatate.4", "Complex", "F144", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 160.0f, 2000.0f, 0.0f, 0.0f, 0.192f, -0.584f, -0.467f, 0.00f },
    { "F145 GentleRZ4", "Complex", "F145", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.380f, 0.875f, -0.749f, 0.00f },
    { "F146 Bendup/Swap", "Complex", "F146", CubeTopology::EightFrameCube, Arch::ComplexBend, 0.0f, 0.0f, 0.0f, 0.0f, -0.176f, 0.529f, -0.592f, 0.00f },
    { "F147 Bendup", "Complex", "F147", CubeTopology::EightFrameCube, Arch::ComplexBend, 0.0f, 0.0f, 0.0f, 0.0f, 0.616f, -0.522f, -0.490f, 0.00f },
    { "F148 SKWEEZIT", "Complex", "F148", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.647f, 0.678f, -0.663f, 0.00f },
    { "F149 Lo/High4", "Complex", "F149", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 0.0f, 0.0f, 0.0f, 0.0f, -0.741f, -0.239f, 0.631f, 0.00f },
    { "F150 SbtleMvmnt4", "Complex", "F150", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.420f, 0.553f, 0.490f, 0.00f },
    { "F151 Buzzy Pad.4", "Complex", "F151", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 65.0f, 250.0f, 2000.0f, 8400.0f, -0.333f, -0.325f, 0.294f, 0.00f },
    { "F152 Bw5kHz+6.4", "Complex", "F152", CubeTopology::FourFrameSquare, Arch::ComplexWidth, 400.0f, 5000.0f, 0.0f, 0.0f, 0.161f, 0.067f, -0.773f, 0.00f },
    { "F153 Bw65Hz/2k.4", "Complex", "F153", CubeTopology::FourFrameSquare, Arch::ComplexWidth, 0.0f, 0.0f, 0.0f, 0.0f, -0.592f, 0.937f, -0.631f, 0.00f },
    { "F154 Bb80Hzbw1.4", "Complex", "F154", CubeTopology::FourFrameSquare, Arch::ComplexWidth, 400.0f, 80.0f, 19500.0f, 80.0f, -0.396f, 0.678f, -0.420f, 0.00f },
    { "F155 HighsTwist4", "Complex", "F155", CubeTopology::FourFrameSquare, Arch::HighpassSweep, 200.0f, 0.0f, 0.0f, 0.0f, -0.655f, -0.663f, 0.600f, 0.00f },
    { "F156 Cubix", "Complex", "F156", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.161f, 0.396f, -0.176f, 0.00f },
    { "F157 Intervallc4", "Complex", "F157", CubeTopology::FourFrameSquare, Arch::ComplexBend, 0.0f, 0.0f, 0.0f, 0.0f, -0.059f, 0.373f, 0.075f, 0.00f },
    { "F158 EvenCuts4", "Complex", "F158", CubeTopology::FourFrameSquare, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, -0.004f, 0.090f, -0.757f, 0.00f },
    { "F159 OddCuts.4", "Complex", "F159", CubeTopology::FourFrameSquare, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, 0.757f, 0.945f, -0.373f, 0.00f },
    { "F160 PWMtrans.4", "Complex", "F160", CubeTopology::FourFrameSquare, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, -0.153f, -0.616f, -0.224f, 0.00f },
    { "F161 HiEndQ.4", "Complex", "F161", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, 0.882f, -0.757f, -0.294f, 0.00f },
    { "F162 BroadRes.4", "Complex", "F162", CubeTopology::FourFrameSquare, Arch::HarmonicPeaks, 80.0f, 160.0f, 320.0f, 2000.0f, 0.067f, 0.647f, -1.000f, 0.00f },
    { "F163 RubberHose4", "Complex", "F163", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 95.0f, 1500.0f, 47.0f, 0.0f, -0.310f, 0.396f, 0.333f, 0.00f },
    { "F164 HeeghCube", "Complex", "F164", CubeTopology::EightFrameCube, Arch::ComplexShifter, 4000.0f, 0.0f, 0.0f, 0.0f, -0.224f, -0.718f, -0.467f, 0.00f },
    { "F165 NoizCube", "Complex", "F165", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.773f, 0.733f, -0.655f, 0.00f },
    { "F166 VelctyTilt", "Complex", "F166", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.208f, 0.561f, 0.467f, 0.00f },
    { "F167 SynthWow4", "Complex", "F167", CubeTopology::FourFrameSquare, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.733f, 0.514f, -0.984f, 0.00f },
    { "F168 CntrySweep4", "Complex", "F168", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.482f, -0.906f, -0.859f, 0.00f },
    { "F169 Diffuser4", "Complex", "F169", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.765f, 0.012f, -0.263f, 0.00f },
    { "F170 MdlySweep4", "Complex", "F170", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.082f, -0.310f, 0.914f, 0.00f },
    { "F171 StrongShimr", "Complex", "F171", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 0.0f, 0.0f, 0.0f, 0.0f, 0.506f, -0.929f, 0.882f, 0.00f },
    { "F172 Acc.Vel-1", "Complex", "F172", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.208f, -0.247f, -0.255f, 0.00f },
    { "F173 Acc.Vel-2", "Complex", "F173", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.020f, -0.624f, -0.020f, 0.00f },
    { "F174 Vel2-Wind", "Complex", "F174", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.098f, -0.576f, 0.247f, 0.00f },
    { "F175 Harmo", "Complex", "F175", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.435f, -0.733f, -0.780f, 0.00f },
    { "F176 Start>EndA", "Complex", "F176", CubeTopology::EightFrameCube, Arch::ComplexShifter, 80.0f, 0.0f, 0.0f, 0.0f, 0.820f, -0.757f, 0.435f, 0.00f },
    { "F177 Start>EndB", "Complex", "F177", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.498f, -0.161f, -0.286f, 0.00f },
    { "F178 MovingPick1", "Complex", "F178", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.780f, -0.145f, 0.922f, 0.00f },
    { "F179 MovingPick2", "Complex", "F179", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.757f, 0.498f, 0.451f, 0.00f },
    { "F180 Mph+Trns1", "Complex", "F180", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.153f, 0.490f, -0.271f, 0.00f },
    { "F181 0>Odds", "Complex", "F181", CubeTopology::EightFrameCube, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, 0.843f, -0.459f, -0.114f, 0.00f },
    { "F182 Comb Voices", "Complex", "F182", CubeTopology::EightFrameCube, Arch::ComplexNotch, 0.0f, 0.0f, 0.0f, 0.0f, 0.631f, -0.914f, 0.796f, 0.00f },
    { "F183 Odd-Ev Hrm", "Complex", "F183", CubeTopology::EightFrameCube, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, 0.176f, 0.671f, -0.216f, 0.00f },
    { "F184 OddHrm+rez", "Complex", "F184", CubeTopology::EightFrameCube, Arch::OddEvenMorph, 0.0f, 0.0f, 0.0f, 0.0f, -0.427f, -0.310f, 0.153f, 0.00f },
    { "F185 EvnHrm+rez", "Complex", "F185", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.333f, 0.976f, 0.184f, 0.00f },
    { "F186 MellowPeaks", "Complex", "F186", CubeTopology::EightFrameCube, Arch::HarmonicPeaks, 0.0f, 0.0f, 0.0f, 0.0f, 0.922f, 0.200f, -0.263f, 0.00f },
    { "F187 AHmBnd.4", "Complex", "F187", CubeTopology::FourFrameSquare, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.004f, -0.396f, 0.584f, 0.00f },
    { "F188 Vintage", "Complex", "F188", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.255f, 0.506f, 0.176f, 0.00f },
    { "F189 MildQPole", "Complex", "F189", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, -0.976f, -0.843f, 0.929f, 0.00f },
    { "F190 Bonk>CO", "Complex", "F190", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.365f, 0.945f, 0.710f, 0.00f },
    { "F191 Speaker", "Complex", "F191", CubeTopology::EightFrameCube, Arch::ComplexSpeaker, 0.0f, 0.0f, 0.0f, 0.0f, -0.333f, 0.349f, -0.733f, 0.00f },
    { "F192 Expander", "Complex", "F192", CubeTopology::EightFrameCube, Arch::ComplexSpeaker, 0.0f, 0.0f, 0.0f, 0.0f, -0.412f, 0.584f, 0.561f, 0.00f },
    { "F193 Separator", "Complex", "F193", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.922f, 0.553f, 0.678f, 0.00f },
    { "F194 MildPolSwap", "Complex", "F194", CubeTopology::EightFrameCube, Arch::Lowpass4Pole, 0.0f, 0.0f, 0.0f, 0.0f, 0.051f, 0.459f, -0.082f, 0.00f },
    { "F195 PoleCross.4", "Distortion", "F195", CubeTopology::FourFrameSquare, Arch::DistortionPoleCross, 0.0f, 0.0f, 0.0f, 0.0f, -0.616f, -0.890f, -0.600f, 1.65f },
    { "F196 ApDistB6.4", "Distortion", "F196", CubeTopology::FourFrameSquare, Arch::DistortionAp, 0.0f, 0.0f, 0.0f, 0.0f, -0.773f, 0.106f, -0.122f, 2.00f },
    { "F197 TubeJam.4", "Distortion", "F197", CubeTopology::FourFrameSquare, Arch::DistortionTubeJam, 0.0f, 0.0f, 0.0f, 0.0f, 0.663f, 0.937f, -0.749f, 2.45f },
    { "F198 Poles 1-7", "Vari-Pole", "F198", CubeTopology::EightFrameCube, Arch::VariPole1to7, 20.0f, 0.0f, 0.0f, 0.0f, 0.114f, -0.365f, -0.427f, 0.00f },
    { "F199 2 Poles", "Vari-Pole", "F199", CubeTopology::EightFrameCube, Arch::VariPole2, 20.0f, 0.0f, 0.0f, 0.0f, -0.741f, 0.867f, 0.278f, 0.00f },
    { "F200 4 Poles A", "Vari-Pole", "F200", CubeTopology::EightFrameCube, Arch::VariPole4, 20.0f, 320.0f, 320.0f, 0.0f, 0.145f, -0.749f, -0.278f, 0.00f },
    { "F201 4 Poles B", "Vari-Pole", "F201", CubeTopology::EightFrameCube, Arch::VariPole4, 20.0f, 0.0f, 0.0f, 0.0f, -0.325f, -0.090f, 0.302f, 0.00f },
    { "F202 4 Poles C", "Vari-Pole", "F202", CubeTopology::EightFrameCube, Arch::VariPole4, 20.0f, 0.0f, 0.0f, 0.0f, -0.169f, -0.451f, 0.788f, 0.00f },
    { "F203 6 Poles", "Vari-Pole", "F203", CubeTopology::EightFrameCube, Arch::VariPole6, 20.0f, 0.0f, 0.0f, 0.0f, 0.451f, 0.482f, 0.216f, 0.00f },
    { "F204 Multipole", "Vari-Pole", "F204", CubeTopology::EightFrameCube, Arch::VariPoleMulti, 0.0f, 0.0f, 0.0f, 0.0f, 0.804f, -0.827f, -0.945f, 0.00f },
    { "F205 Tracker", "Tracking", "F205", CubeTopology::EightFrameCube, Arch::TrackingLP, 20.0f, 0.0f, 0.0f, 0.0f, -0.788f, 0.545f, -0.576f, 0.00f },
    { "F206 Tracker 2", "Tracking", "F206", CubeTopology::EightFrameCube, Arch::TrackingPeak, 0.0f, 0.0f, 0.0f, 0.0f, 0.937f, -0.122f, 0.137f, 0.00f },
    { "F207 Tracker 3", "Tracking", "F207", CubeTopology::EightFrameCube, Arch::TrackingChord, 0.0f, 0.0f, 0.0f, 0.0f, 0.420f, -0.741f, -0.561f, 0.00f },
    { "F208 Tracker5ths", "Tracking", "F208", CubeTopology::EightFrameCube, Arch::TrackingFifths, 0.0f, 0.0f, 0.0f, 0.0f, -0.459f, 0.302f, 0.153f, 0.00f },
    { "F209 InFifths.4", "Tracking", "F209", CubeTopology::FourFrameSquare, Arch::TrackingFifths, 65.0f, 16640.0f, 65.0f, 16640.0f, -0.945f, 0.992f, 0.976f, 0.00f },
    { "F210 HarmTracker", "Tracking", "F210", CubeTopology::EightFrameCube, Arch::TrackingHarm, 0.0f, 0.0f, 0.0f, 0.0f, 0.545f, -0.561f, 0.490f, 0.00f },
    { "F211 1BndPrmtrcA", "ParaTrack", "F211", CubeTopology::EightFrameCube, Arch::ParaTrack1Band, 20.0f, 0.0f, 0.0f, 0.0f, 0.561f, -0.561f, 0.529f, 0.00f },
    { "F212 1BndPrmtrcB", "ParaTrack", "F212", CubeTopology::EightFrameCube, Arch::ParaTrack1Band, 80.0f, 18000.0f, 0.0f, 0.0f, 1.000f, -0.114f, -0.200f, 0.00f },
    { "F213 1BndPrmtrcC", "ParaTrack", "F213", CubeTopology::EightFrameCube, Arch::ParaTrack1Band, 80.0f, 18000.0f, 0.0f, 0.0f, 0.192f, -1.000f, 0.522f, 0.00f },
    { "F214 1BndPrmtrcD", "ParaTrack", "F214", CubeTopology::EightFrameCube, Arch::ParaTrack1Band, 80.0f, 18000.0f, 0.0f, 0.0f, -0.145f, -0.020f, -0.404f, 0.00f },
    { "F215 MultiMetricA", "ParaTrack", "F215", CubeTopology::EightFrameCube, Arch::ParaTrackMulti, 40.0f, 0.0f, 0.0f, 0.0f, 0.875f, 0.906f, -0.757f, 0.00f },
    { "F216 MultiMetricB", "ParaTrack", "F216", CubeTopology::EightFrameCube, Arch::ParaTrackMulti, 80.0f, 18000.0f, 0.0f, 0.0f, -0.208f, -0.671f, 0.624f, 0.00f },
    { "F217 MultiMetricC", "ParaTrack", "F217", CubeTopology::EightFrameCube, Arch::ParaTrackMulti, 80.0f, 18000.0f, 0.0f, 0.0f, -0.796f, 0.522f, -0.176f, 0.00f },
    { "F218 Omni Metric", "ParaTrack", "F218", CubeTopology::EightFrameCube, Arch::OmniMetric, 0.0f, 0.0f, 0.0f, 0.0f, 0.404f, 0.898f, 0.741f, 0.00f },
    { "F219 HrmncPeaks", "Harmonic", "F219", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.325f, -0.020f, 0.725f, 0.00f },
    { "F220 HrmncPeaks2", "Harmonic", "F220", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.239f, 0.357f, -0.012f, 0.00f },
    { "F221 InHarMetric", "Harmonic", "F221", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.914f, 0.867f, -0.788f, 0.00f },
    { "F222 HarmShifter", "Harmonic", "F222", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.922f, -0.820f, 0.137f, 0.00f },
    { "F223 HarmShiftr2", "Harmonic", "F223", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.537f, -0.780f, -0.780f, 0.00f },
    { "F224 HarmShiftr3", "Harmonic", "F224", CubeTopology::EightFrameCube, Arch::HarmonicShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.412f, 0.945f, -0.976f, 0.00f },
    { "F225 Phaser", "Harmonic", "F225", CubeTopology::EightFrameCube, Arch::HarmonicPhaser, 0.0f, 0.0f, 0.0f, 0.0f, -0.255f, 0.373f, 0.145f, 0.00f },
    { "F226 HrmncPhaser", "Harmonic", "F226", CubeTopology::EightFrameCube, Arch::HarmonicPhaser, 0.0f, 0.0f, 0.0f, 0.0f, 0.647f, -0.475f, 0.333f, 0.00f },
    { "F227 HrmncPhsr2", "Harmonic", "F227", CubeTopology::EightFrameCube, Arch::HarmonicPhaser, 0.0f, 0.0f, 0.0f, 0.0f, 0.318f, -0.961f, 0.796f, 0.00f },
    { "F228 Wide Bands", "Harmonic", "F228", CubeTopology::EightFrameCube, Arch::HarmonicWideBand, 0.0f, 0.0f, 0.0f, 0.0f, 0.584f, -0.200f, 0.137f, 0.00f },
    { "F229 New Boost", "Harmonic", "F229", CubeTopology::EightFrameCube, Arch::EqBassBoost, 0.0f, 0.0f, 0.0f, 0.0f, -0.114f, -0.961f, 0.067f, 0.00f },
    { "F230 Vowel Space2", "Vocal", "F230", CubeTopology::EightFrameCube, Arch::VowelSpace2, 0.0f, 0.0f, 0.0f, 0.0f, 0.671f, -0.992f, -0.137f, 0.00f },
    { "F231 Vowel Space3", "Vocal", "F231", CubeTopology::EightFrameCube, Arch::VowelSpace3, 0.0f, 0.0f, 0.0f, 0.0f, -0.443f, 0.341f, 0.443f, 0.00f },
    { "F232 Oh Shaper", "Vocal", "F232", CubeTopology::EightFrameCube, Arch::VowelShaperO, 0.0f, 0.0f, 0.0f, 0.0f, 0.435f, 0.969f, -0.318f, 0.00f },
    { "F233 Ah Shaper", "Vocal", "F233", CubeTopology::EightFrameCube, Arch::VowelShaperA, 0.0f, 0.0f, 0.0f, 0.0f, 0.341f, 0.443f, -0.208f, 0.00f },
    { "F234 Oo Shaper", "Vocal", "F234", CubeTopology::EightFrameCube, Arch::VowelShaperU, 0.0f, 0.0f, 0.0f, 0.0f, -0.075f, 0.004f, -0.114f, 0.00f },
    { "F235 FrmntShaper", "Instrument", "F235", CubeTopology::EightFrameCube, Arch::InstPercussion, 0.0f, 0.0f, 0.0f, 0.0f, 0.318f, -0.608f, 0.600f, 0.00f },
    { "F236 Piano LP.4", "Instrument", "F236", CubeTopology::FourFrameSquare, Arch::InstPiano, 0.0f, 0.0f, 0.0f, 0.0f, 0.216f, 0.890f, -0.639f, 0.00f },
    { "F237 PianoSndBrd", "Instrument", "F237", CubeTopology::EightFrameCube, Arch::InstPiano, 8000.0f, 0.0f, 0.0f, 0.0f, -0.647f, 0.169f, 0.843f, 0.00f },
    { "F238 Strike Cube", "Instrument", "F238", CubeTopology::EightFrameCube, Arch::InstPercussion, 0.0f, 0.0f, 0.0f, 0.0f, 0.286f, -0.569f, 0.702f, 0.00f },
    { "F239 Clav Curves", "Instrument", "F239", CubeTopology::EightFrameCube, Arch::InstClav, 20.0f, 800.0f, 284.0f, 0.0f, 0.004f, 0.514f, -0.208f, 0.00f },
    { "F240 Symphony", "Instrument", "F240", CubeTopology::EightFrameCube, Arch::InstString, 0.0f, 0.0f, 0.0f, 0.0f, 0.655f, -0.020f, 0.129f, 0.00f },
    { "F241 String Cube", "Instrument", "F241", CubeTopology::EightFrameCube, Arch::InstString, 0.0f, 0.0f, 0.0f, 0.0f, -0.827f, 0.255f, -0.545f, 0.00f },
    { "F242 Swell Cube", "Instrument", "F242", CubeTopology::EightFrameCube, Arch::InstSwell, 0.0f, 0.0f, 0.0f, 0.0f, -0.380f, -0.396f, -0.318f, 0.00f },
    { "F243 Quartet.4", "Instrument", "F243", CubeTopology::FourFrameSquare, Arch::InstString, 1600.0f, 0.0f, 0.0f, 0.0f, -0.090f, 0.671f, 0.859f, 0.00f },
    { "F244 Mellotron.4", "Instrument", "F244", CubeTopology::FourFrameSquare, Arch::InstMellotron, 0.0f, 0.0f, 0.0f, 0.0f, 0.804f, -0.302f, 0.027f, 0.00f },
    { "F245 Cello", "Instrument", "F245", CubeTopology::EightFrameCube, Arch::InstString, 0.0f, 0.0f, 0.0f, 0.0f, 0.451f, 0.482f, 0.490f, 0.00f },
    { "F246 Key Squeak", "Instrument", "F246", CubeTopology::EightFrameCube, Arch::InstPiano, 8800.0f, 8620.0f, 0.0f, 0.0f, -0.333f, 0.467f, 0.404f, 0.00f },
    { "F247 Pluck.4", "Instrument", "F247", CubeTopology::FourFrameSquare, Arch::InstGuitar, 120.0f, 600.0f, 0.0f, 0.0f, 0.694f, 0.773f, -0.365f, 0.00f },
    { "F248 Pick It", "Instrument", "F248", CubeTopology::EightFrameCube, Arch::InstGuitar, 0.0f, 0.0f, 0.0f, 0.0f, -0.639f, 0.522f, 0.522f, 0.00f },
    { "F249 El Pick It", "Instrument", "F249", CubeTopology::EightFrameCube, Arch::InstGuitar, 0.0f, 0.0f, 0.0f, 0.0f, -0.725f, 0.749f, -0.804f, 0.00f },
    { "F250 ElGuit Cube", "Instrument", "F250", CubeTopology::EightFrameCube, Arch::InstGuitar, 0.0f, 0.0f, 0.0f, 0.0f, -0.655f, -0.922f, -0.757f, 0.00f },
    { "F251 ElGuit Pick", "Instrument", "F251", CubeTopology::EightFrameCube, Arch::InstGuitar, 0.0f, 0.0f, 0.0f, 0.0f, -0.310f, -0.098f, 0.773f, 0.00f },
    { "F252 Breather 1", "Instrument", "F252", CubeTopology::EightFrameCube, Arch::InstBreath, 0.0f, 0.0f, 0.0f, 0.0f, 0.075f, -0.302f, 0.365f, 0.00f },
    { "F253 Breather 2", "Instrument", "F253", CubeTopology::EightFrameCube, Arch::InstBreath, 0.0f, 0.0f, 0.0f, 0.0f, -0.592f, -0.012f, -0.090f, 0.00f },
    { "F254 WindNoise 1", "Instrument", "F254", CubeTopology::EightFrameCube, Arch::InstNoise, 0.0f, 0.0f, 0.0f, 0.0f, -0.239f, -0.122f, 0.098f, 0.00f },
    { "F255 WindNoise 2", "Instrument", "F255", CubeTopology::EightFrameCube, Arch::InstNoise, 0.0f, 0.0f, 0.0f, 0.0f, -0.686f, -0.090f, -0.561f, 0.00f },
    { "F256 Blow Cube", "Instrument", "F256", CubeTopology::EightFrameCube, Arch::InstWind, 0.0f, 0.0f, 0.0f, 0.0f, 0.278f, 0.231f, -0.020f, 0.00f },
    { "F257 Overblow", "Instrument", "F257", CubeTopology::EightFrameCube, Arch::InstWind, 0.0f, 0.0f, 0.0f, 0.0f, 0.600f, -0.914f, 0.882f, 0.00f },
    { "F258 Wind Filter", "Instrument", "F258", CubeTopology::EightFrameCube, Arch::InstWind, 12000.0f, 1000.0f, 870.0f, 1000.0f, 0.639f, -0.114f, -0.427f, 0.00f },
    { "F259 FlutBreth.4", "Instrument", "F259", CubeTopology::FourFrameSquare, Arch::InstWind, 100.0f, 1200.0f, 700.0f, 0.0f, 0.373f, 0.467f, -0.498f, 0.00f },
    { "F260 VClarinet.4", "Instrument", "F260", CubeTopology::FourFrameSquare, Arch::InstClarinet, 0.0f, 0.0f, 0.0f, 0.0f, 0.773f, 0.333f, -0.890f, 0.00f },
    { "F261 New Mute.4", "Instrument", "F261", CubeTopology::FourFrameSquare, Arch::ComplexBrass, 0.0f, 0.0f, 0.0f, 0.0f, 0.255f, -0.412f, 0.020f, 0.00f },
    { "F262 Trempeto.4", "Instrument", "F262", CubeTopology::FourFrameSquare, Arch::ComplexBrass, 50.0f, 1000.0f, 0.0f, 0.0f, 0.176f, -0.882f, -0.302f, 0.00f },
    { "F263 SfBrzando.4", "Instrument", "F263", CubeTopology::FourFrameSquare, Arch::ComplexBrass, 140.0f, 5000.0f, 0.0f, 0.0f, -0.176f, 0.153f, 0.286f, 0.00f },
    { "F264 UduFilter.4", "Instrument", "F264", CubeTopology::FourFrameSquare, Arch::InstPercussion, 240.0f, 0.0f, 0.0f, 0.0f, 0.569f, 0.231f, -0.514f, 0.00f },
    { "F265 Hip Kick", "Instrument", "F265", CubeTopology::EightFrameCube, Arch::InstPercussion, 0.0f, 0.0f, 0.0f, 0.0f, 0.020f, -0.475f, -0.137f, 0.00f },
    { "F266 Cymbal Cube", "Instrument", "F266", CubeTopology::EightFrameCube, Arch::InstCymbal, 0.0f, 0.0f, 0.0f, 0.0f, -0.043f, -0.051f, -0.192f, 0.00f },
    { "F267 ChimeFlange", "Instrument", "F267", CubeTopology::EightFrameCube, Arch::InstChime, 0.0f, 0.0f, 0.0f, 0.0f, 0.914f, -0.482f, 0.820f, 0.00f },
    { "F268 CableRing.4", "Misc", "F268", CubeTopology::FourFrameSquare, Arch::MiscCableRing, 0.0f, 0.0f, 0.0f, 0.0f, -0.027f, 0.702f, -0.443f, 0.00f },
    { "F269 TensionWire", "Misc", "F269", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.592f, 0.004f, -0.451f, 0.00f },
    { "F270 Auto Clang", "Misc", "F270", CubeTopology::EightFrameCube, Arch::MiscClang, 0.0f, 0.0f, 0.0f, 0.0f, -0.404f, -0.396f, -0.929f, 0.00f },
    { "F271 Dragon Claw", "Misc", "F271", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, 0.843f, -0.082f, -0.584f, 0.00f },
    { "F272 Spectra", "Misc", "F272", CubeTopology::EightFrameCube, Arch::MiscSpectra, 0.0f, 0.0f, 0.0f, 0.0f, 0.349f, -0.137f, 0.678f, 0.00f },
    { "F273 RippleSheet", "Misc", "F273", CubeTopology::EightFrameCube, Arch::MiscWater, 0.0f, 0.0f, 0.0f, 0.0f, 0.835f, 0.239f, -0.200f, 0.00f },
    { "F274 Clear Water", "Misc", "F274", CubeTopology::EightFrameCube, Arch::MiscWater, 0.0f, 0.0f, 0.0f, 0.0f, 0.725f, 0.467f, 0.373f, 0.00f },
    { "F275 Invisible", "Misc", "F275", CubeTopology::EightFrameCube, Arch::MiscInvisible, 269.0f, 810.0f, 0.0f, 0.0f, 0.035f, 0.129f, -0.875f, 0.00f },
    { "F276 Wine Glass", "Misc", "F276", CubeTopology::EightFrameCube, Arch::MiscWineGlass, 1000.0f, 2500.0f, 18000.0f, 82.0f, 0.420f, -0.882f, -0.984f, 0.00f },
    { "F277 SnakeCros.4", "Misc", "F277", CubeTopology::FourFrameSquare, Arch::MiscSnake, 810.0f, 640.0f, 2600.0f, 4000.0f, 0.827f, -0.404f, -0.396f, 0.00f },
    { "F278 Analog.4", "Misc", "F278", CubeTopology::FourFrameSquare, Arch::MiscAnalog, 2500.0f, 44.0f, 11500.0f, 0.0f, 0.851f, 0.780f, 0.122f, 0.00f },
    { "F279 Skrtch Cube", "Misc", "F279", CubeTopology::EightFrameCube, Arch::ComplexShifter, 0.0f, 0.0f, 0.0f, 0.0f, -0.969f, -0.435f, 0.820f, 0.00f },
    { "F280 KitchenSink", "Misc", "F280", CubeTopology::EightFrameCube, Arch::ComplexShifter, 130.0f, 0.0f, 0.0f, 0.0f, 0.231f, -0.796f, 0.294f, 0.00f },
    { "F281 Head Pan 1", "Misc", "F281", CubeTopology::EightFrameCube, Arch::HeadPan1, 0.0f, 0.0f, 0.0f, 0.0f, -0.812f, -0.388f, -0.773f, 0.00f },
    { "F282 Head Pan 2", "Misc", "F282", CubeTopology::EightFrameCube, Arch::HeadPan2, 0.0f, 0.0f, 0.0f, 0.0f, -0.984f, 0.388f, 0.718f, 0.00f },
    { "F283 Arpeggio", "Misc", "F283", CubeTopology::EightFrameCube, Arch::MiscArpeggio, 0.0f, 0.0f, 0.0f, 0.0f, 0.067f, 0.529f, -0.710f, 0.00f },
    { "F284 HeavyFilt.4", "Misc", "F284", CubeTopology::FourFrameSquare, Arch::MiscHeavy, 2500.0f, 14000.0f, 4000.0f, 0.0f, 0.812f, 0.765f, -0.129f, 0.00f },
    { "F285 Noiz Cube 2", "Misc", "F285", CubeTopology::EightFrameCube, Arch::MiscNoiz, 0.0f, 0.0f, 0.0f, 0.0f, -0.278f, -0.349f, 1.000f, 0.00f },
    { "F286 Feedback", "Distortion", "F286", CubeTopology::EightFrameCube, Arch::DistortionFeedback, 0.0f, 0.0f, 0.0f, 0.0f, -0.624f, -0.129f, 0.882f, 2.15f },
    { "F287 AllPoleDist", "Distortion", "F287", CubeTopology::EightFrameCube, Arch::DistortionAllPole, 0.0f, 0.0f, 0.0f, 0.0f, 0.247f, -0.333f, 0.263f, 2.35f },
    { "F288 AllPoleDst2", "Distortion", "F288", CubeTopology::EightFrameCube, Arch::DistortionAllPole2, 0.0f, 0.0f, 0.0f, 0.0f, -0.498f, 0.490f, 0.090f, 2.60f }
};

inline BiquadPoleZero makePZ(float pf, float pr, float zf = 20000.0f, float zr = 0.0f,
                             float b0 = 1.0f, float gainScale = 1.0f) noexcept {
    BiquadPoleZero pz;
    pz.poleFreqHz = std::clamp(pf, 22.0f, 19500.0f);
    pz.poleRadius = std::clamp(pr, 0.0f, 0.992f);
    pz.zeroFreqHz = std::clamp(zf, 22.0f, 19500.0f);
    pz.zeroRadius = std::clamp(zr, 0.0f, 0.992f);
    pz.b0 = b0;
    const float wP = 6.2831853f * pz.poleFreqHz / 44100.0f;
    const float wZ = 6.2831853f * pz.zeroFreqHz / 44100.0f;
    const float denDC = std::max(0.0001f, 1.0f - 2.0f * pz.poleRadius * std::cos(wP) + pz.poleRadius * pz.poleRadius);
    const float numDC = std::max(0.0001f, 1.0f - 2.0f * pz.zeroRadius * std::cos(wZ) + pz.zeroRadius * pz.zeroRadius);
    pz.gain = std::clamp((denDC / numDC) * gainScale, 0.001f, 4.0f);
    return pz;
}

inline BiquadPoleZero makeBypass() noexcept {
    BiquadPoleZero pz;
    pz.poleFreqHz = 1000.0f;
    pz.poleRadius = 0.0f;
    pz.zeroFreqHz = 1000.0f;
    pz.zeroRadius = 0.0f;
    pz.b0 = 1.0f;
    pz.gain = 1.0f;
    return pz;
}

inline void fillFormantFrame(ZPlaneFrame& fr, const float f[5], float shift, float r, float zr, float gain = 0.92f) noexcept {
    for (int s = 0; s < 7; ++s) {
        if (s < 5) {
            const float pf = f[s] * shift;
            const float zf = (s < 4) ? std::sqrt(f[s] * f[s + 1]) * shift : pf * 1.38f;
            fr.sections[s] = makePZ(pf, r, zf, zr, 1.0f, gain);
        } else {
            fr.sections[s] = makeBypass();
        }
    }
}

inline void fillPeaksFrame(ZPlaneFrame& fr, const float* freqs, int count, float shift, float r, float zRatio, float zr) noexcept {
    for (int s = 0; s < 7; ++s) {
        if (s < count) {
            const float pf = freqs[s] * shift;
            fr.sections[s] = makePZ(pf, r, pf * zRatio, zr, 1.0f, 0.95f);
        } else {
            fr.sections[s] = makeBypass();
        }
    }
}

ZPlaneCube buildOne(const FilterSpec& sp) noexcept {
    ZPlaneCube cube;
    cube.name = sp.name;
    cube.category = sp.category;
    cube.manualFamily = sp.code;
    cube.topology = sp.topology;
    cube.outputTrim = 0.72f;
    cube.distortionDrive = sp.distDrive;

    const float vA[5] = { 800.0f, 1150.0f, 2800.0f, 3500.0f, 4950.0f };
    const float vE[5] = { 400.0f, 1600.0f, 2700.0f, 3300.0f, 4900.0f };
    const float vO[5] = { 450.0f,  800.0f, 2830.0f, 3500.0f, 4950.0f };
    const float vU[5] = { 325.0f,  700.0f, 2530.0f, 3500.0f, 4950.0f };
    const float vAE[5] = { 660.0f, 1720.0f, 2410.0f, 3300.0f, 4500.0f };
    const float vEH[5] = { 530.0f, 1840.0f, 2480.0f, 3400.0f, 4600.0f };
    const float vER[5] = { 490.0f, 1350.0f, 1690.0f, 3100.0f, 4400.0f };
    const float vUH[5] = { 640.0f, 1190.0f, 2390.0f, 3200.0f, 4450.0f };
    const float vSchwa[5] = { 500.0f, 1500.0f, 2500.0f, 3500.0f, 4500.0f };

    // Subtle per-filter unique tuning offsets derived deterministically from ID/name
    const float fTilt = std::pow(2.0f, sp.seedA * 0.22f);
    const float rOff  = sp.seedB * 0.035f;
    const float zOff  = sp.seedC * 0.04f;

    const int nCorners = (sp.topology == CubeTopology::FourFrameSquare || sp.topology == CubeTopology::FourFrameGainReduced) ? 4 : 8;

    auto setCorner = [&](int cIdx, auto&& fn) {
        const int f = cIdx & 1;
        const int m = (cIdx >> 1) & 1;
        const int t = (cIdx >> 2) & 1;
        fn(cube.corners[cIdx], f, m, t);
    };

    switch (sp.arch) {
        case Arch::NullBypass:
            cube.outputTrim = 1.0f;
            for (int c = 0; c < 8; ++c)
                for (int s = 0; s < 7; ++s) cube.corners[c].sections[s] = makeBypass();
            break;

        case Arch::FlangeF001: {
            const float lo[5] = { 100.0f, 200.0f, 400.0f, 500.0f, 800.0f };
            const float hi[5] = { 11799.0f, 13813.0f, 16169.0f, 17495.0f, 18928.0f };
            cube.outputTrim = 0.78f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int) {
                for (int s = 0; s < 5; ++s) {
                    const float nf = (m == 0) ? (lo[s] * (f ? 4.0f : 1.0f)) : hi[s];
                    const float zr = (m == 0) ? 0.96f : (f ? 0.0f : 0.70f);
                    fr.sections[s] = makePZ(nf * 0.92f, m ? 0.3f : 0.72f, nf, zr);
                }
                fr.sections[5] = makePZ((m == 0) ? 2800.0f : 18500.0f, m ? 0.25f : 0.65f);
                fr.sections[6] = makeBypass();
            });
            break;
        }

        case Arch::FlangeF003: {
            const float base[6] = { 50.0f, 100.0f, 200.0f, 400.0f, 800.0f, 1600.0f };
            cube.outputTrim = 0.76f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int) {
                for (int s = 0; s < 6; ++s) {
                    const float nf = m ? (10200.0f + s * 1450.0f) : base[s] * (f ? 8.0f : 1.0f);
                    fr.sections[s] = makePZ(nf * 0.88f, 0.72f, nf, m ? 0.60f : 0.965f);
                }
                fr.sections[6] = makeBypass();
            });
            break;
        }

        case Arch::FlangeRatio161: {
            cube.outputTrim = 0.74f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float start = f ? 325.0f : (40.0f * fTilt);
                const float ratio = m ? 1.18f : 1.61f;
                for (int s = 0; s < 7; ++s) {
                    const float nf = m ? (10000.0f + s * 1300.0f) : (start * std::pow(ratio, static_cast<float>(s)));
                    fr.sections[s] = makePZ(nf * 0.9f, 0.68f, nf, std::clamp(0.95f - m * 0.25f + t * 0.03f, 0.3f, 0.98f));
                }
            });
            break;
        }

        case Arch::FlangeOctave:
        case Arch::FlangePeakNotch:
        case Arch::FlangeBright:
        case Arch::FlangeReveal: {
            cube.outputTrim = 0.75f;
            const bool isBright = (sp.arch == Arch::FlangeBright);
            const bool isReveal = (sp.arch == Arch::FlangeReveal);
            const bool isPN = (sp.arch == Arch::FlangePeakNotch);
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float base = (f ? 880.0f : 160.0f) * fTilt;
                const float spread = isBright ? (m ? 1.25f : 2.0f) : (m ? 1.85f : 1.48f);
                const float zr = (isReveal && m == 0) ? 0.05f : std::clamp((t ? 0.97f : 0.91f) + zOff, 0.55f, 0.985f);
                const float pr = (isReveal && m == 0) ? 0.05f : std::clamp((isPN ? 0.90f : 0.72f) + rOff, 0.45f, 0.96f);
                for (int s = 0; s < 7; ++s) {
                    const float nf = isBright && m ? (14500.0f + s * 780.0f) : (base * std::pow(spread, static_cast<float>(s) * 0.58f));
                    fr.sections[s] = makePZ(nf, pr, nf * (isPN ? 1.18f : 1.07f), zr);
                }
            });
            break;
        }

        case Arch::ParavowelAE:
        case Arch::ParavowelAELP:
        case Arch::ParavowelAO:
        case Arch::ParavowelAOLP:
        case Arch::ParavowelAU:
        case Arch::ParavowelUO:
        case Arch::ParavowelEO:
        case Arch::ParavowelEOAE: {
            cube.outputTrim = 0.66f;
            const bool hasLP = (sp.arch == Arch::ParavowelAELP || sp.arch == Arch::ParavowelAOLP);
            const float* m0 = vA; const float* m1 = vE;
            if (sp.arch == Arch::ParavowelAO || sp.arch == Arch::ParavowelAOLP) { m0 = vA; m1 = vO; }
            else if (sp.arch == Arch::ParavowelAU) { m0 = vA; m1 = vU; }
            else if (sp.arch == Arch::ParavowelUO) { m0 = vU; m1 = vO; }
            else if (sp.arch == Arch::ParavowelEO) { m0 = vE; m1 = vO; }
            else if (sp.arch == Arch::ParavowelEOAE) { m0 = vE; m1 = vA; }
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float* vow = (sp.arch == Arch::ParavowelEOAE && t) ? (m ? vE : vO) : (m ? m1 : m0);
                const float shift = (f ? 1.38f : 0.80f) * fTilt;
                const float r = std::clamp((t ? 0.965f : 0.90f) + rOff, 0.72f, 0.982f);
                const float zr = t ? 0.92f : 0.80f;
                fillFormantFrame(fr, vow, shift, r, zr, 0.92f);
                if (hasLP) fr.sections[5] = makePZ(t ? 9500.0f : 3200.0f, 0.68f);
            });
            break;
        }

        case Arch::VowelSpaceCube: {
            cube.outputTrim = 0.64f;
            // Manual F043: Morph sweeps F1 (150-850Hz), Freq sweeps F2 (500-2500Hz), Trans2 = stress (schwa -> full)
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float f1 = m ? 850.0f : 150.0f;
                const float f2 = f ? 2500.0f : 500.0f;
                const float vow[5] = {
                    t ? f1 : (0.5f * f1 + 250.0f),
                    t ? f2 : (0.5f * f2 + 750.0f),
                    t ? 2650.0f : 2500.0f,
                    t ? 3450.0f : 3500.0f,
                    4900.0f
                };
                fillFormantFrame(fr, vow, 1.0f, t ? 0.965f : 0.82f, t ? 0.90f : 0.65f, 0.92f);
            });
            break;
        }

        case Arch::VowelSpace2: {
            cube.outputTrim = 0.64f;
            const float* grid[8] = { vU, vO, vER, vA, vUH, vEH, vE, vAE };
            for (int c = 0; c < 8; ++c)
                fillFormantFrame(cube.corners[c], grid[c], 1.0f, 0.96f, 0.90f, 0.92f);
            break;
        }

        case Arch::VowelSpace3: {
            cube.outputTrim = 0.64f;
            const float* stressed[4] = { vU, vE, vA, vAE };
            for (int c = 0; c < 8; ++c) {
                const bool t = (c >= 4);
                fillFormantFrame(cube.corners[c], t ? stressed[c & 3] : vSchwa, 1.0f, t ? 0.968f : 0.80f, t ? 0.91f : 0.62f, 0.92f);
            }
            break;
        }

        case Arch::VowelShaperO:
        case Arch::VowelShaperA:
        case Arch::VowelShaperU: {
            const float* vow = (sp.arch == Arch::VowelShaperO) ? vO : ((sp.arch == Arch::VowelShaperA) ? vA : vU);
            cube.outputTrim = 0.72f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float shift = (f ? 1.55f : 0.72f) * fTilt;
                const float r = m ? 0.86f : 0.96f;
                if (t == 0) { // notch mode
                    for (int s = 0; s < 5; ++s) fr.sections[s] = makePZ(vow[s] * shift * 0.95f, 0.70f, vow[s] * shift, r);
                    fr.sections[5] = fr.sections[6] = makeBypass();
                } else { // peak mode
                    fillFormantFrame(fr, vow, shift, r, 0.85f, 0.92f);
                }
            });
            break;
        }

        case Arch::VocalSweep:
        case Arch::VocalRoar: {
            cube.outputTrim = 0.66f;
            const bool roar = (sp.arch == Arch::VocalRoar);
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float* vow = roar ? (m ? vA : vO) : (m ? (t ? vE : vA) : (t ? vU : vO));
                const float shift = (f ? 1.45f : 0.76f) * fTilt * (roar ? 0.78f : 1.0f);
                fillFormantFrame(fr, vow, shift, std::clamp((t ? 0.965f : 0.91f) + rOff, 0.75f, 0.985f), 0.88f, 0.92f);
            });
            break;
        }

        case Arch::LowpassBrickwall:
        case Arch::Lowpass2Pole:
        case Arch::Lowpass4Pole:
        case Arch::Lowpass2to4Pole:
        case Arch::LowpassGentle:
        case Arch::VarSlopeLP: {
            cube.outputTrim = 0.60f;
            const float loFc = (sp.f0 >= 40.0f && sp.f0 <= 1200.0f) ? sp.f0 : 120.0f;
            const float hiFc = (sp.f1 >= 1500.0f) ? sp.f1 : ((sp.arch == Arch::LowpassBrickwall) ? 3400.0f : 14000.0f);
            const int basePoles = (sp.arch == Arch::Lowpass2Pole) ? 1 : ((sp.arch == Arch::LowpassBrickwall) ? 6 : 2);
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float fc = (m ? hiFc : loFc) * (f ? 1.35f : 0.85f) * fTilt;
                int poles = basePoles;
                if (sp.arch == Arch::Lowpass2to4Pole) poles = t ? 1 : 2;
                else if (sp.arch == Arch::VarSlopeLP) poles = m ? 5 : 1;
                const float r = std::clamp(((sp.arch == Arch::LowpassGentle) ? 0.52f : (t ? 0.92f : 0.78f)) + f * 0.06f + rOff, 0.35f, 0.96f);
                for (int s = 0; s < 7; ++s)
                    fr.sections[s] = (s < poles) ? makePZ(fc * (1.0f + s * 0.03f), r) : makeBypass();
            });
            break;
        }

        case Arch::HighpassSweep: {
            cube.outputTrim = 0.72f;
            const float loFc = (sp.f0 >= 40.0f && sp.f0 <= 1000.0f) ? sp.f0 : 160.0f;
            const float hiFc = (sp.f1 >= 1000.0f) ? sp.f1 : 3200.0f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float fc = (m ? hiFc : loFc) * fTilt;
                const float r = std::clamp((f ? 0.90f : 0.72f) + (t ? 0.04f : 0.0f) + rOff, 0.4f, 0.95f);
                for (int s = 0; s < 3; ++s) fr.sections[s] = makePZ(fc * (1.0f + s * 0.12f), r, 35.0f, 0.96f);
                for (int s = 3; s < 7; ++s) fr.sections[s] = makeBypass();
            });
            break;
        }

        case Arch::EqBass:
        case Arch::EqBassBoost:
        case Arch::EqKick:
        case Arch::EqSnare:
        case Arch::EqHiHat: {
            cube.outputTrim = 0.84f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                if (sp.arch == Arch::EqHiHat) {
                    fr.sections[0] = makePZ(f ? 8500.0f : 5200.0f, m ? 0.88f : 0.65f, 180.0f, 0.82f);
                    fr.sections[1] = makePZ(13500.0f * fTilt, t ? 0.84f : 0.62f, 450.0f, 0.72f);
                    for (int s = 2; s < 7; ++s) fr.sections[s] = makeBypass();
                } else if (sp.arch == Arch::EqSnare) {
                    fr.sections[0] = makePZ(140.0f, 0.76f, 220.0f, 0.35f);
                    fr.sections[1] = makePZ(f ? 320.0f : 640.0f, m ? 0.86f : 0.68f, 950.0f, 0.40f);
                    fr.sections[2] = makePZ(m ? 4200.0f : 2200.0f, t ? 0.50f : 0.72f);
                    for (int s = 3; s < 7; ++s) fr.sections[s] = makeBypass();
                } else if (sp.arch == Arch::EqKick) {
                    fr.sections[0] = makePZ(62.0f * fTilt, m ? 0.90f : 0.75f, 38.0f, 0.40f);
                    fr.sections[1] = makePZ(t ? 3200.0f : 420.0f, f ? 0.52f : 0.70f);
                    for (int s = 2; s < 7; ++s) fr.sections[s] = makeBypass();
                } else {
                    const float notchF = (sp.arch == Arch::EqBass) ? 196.0f : 320.0f;
                    fr.sections[0] = makePZ(68.0f * fTilt, m ? 0.85f : 0.68f, 132.0f, 0.25f);
                    fr.sections[1] = makePZ(f ? 1200.0f : 240.0f, 0.58f, notchF, f ? 0.25f : 0.85f);
                    fr.sections[2] = makePZ(m ? 4800.0f : 2059.0f, f ? 0.72f : 0.45f);
                    for (int s = 3; s < 7; ++s) fr.sections[s] = makeBypass();
                }
            });
            break;
        }

        case Arch::VariPole1to7:
        case Arch::VariPole2:
        case Arch::VariPole4:
        case Arch::VariPole6:
        case Arch::VariPoleMulti: {
            cube.outputTrim = 0.62f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float fc = (m ? 9500.0f : 90.0f) * fTilt;
                int poles = 4;
                if (sp.arch == Arch::VariPole1to7) poles = f ? 7 : 1;
                else if (sp.arch == Arch::VariPole2) poles = 1;
                else if (sp.arch == Arch::VariPole4) poles = 2;
                else if (sp.arch == Arch::VariPole6) poles = 3;
                else poles = t ? 6 : 2;
                const float r = std::clamp((t ? 0.93f : 0.74f) + (f && sp.arch == Arch::VariPole2 ? 0.08f : 0.0f) + rOff, 0.4f, 0.96f);
                for (int s = 0; s < 7; ++s)
                    fr.sections[s] = (s < poles) ? makePZ(fc * (1.0f + s * 0.05f), r) : makeBypass();
            });
            break;
        }

        case Arch::TrackingLP:
        case Arch::TrackingPeak:
        case Arch::TrackingChord:
        case Arch::TrackingFifths:
        case Arch::TrackingHarm: {
            cube.outputTrim = 0.70f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float root = (f ? 520.0f : 130.0f) * fTilt;
                if (sp.arch == Arch::TrackingLP) {
                    const float fc = m ? 11000.0f : 120.0f;
                    const float r = t ? 0.95f : (f ? 0.88f : 0.65f);
                    for (int s = 0; s < 4; ++s) fr.sections[s] = makePZ(fc * (1.0f + s * 0.04f), r);
                    for (int s = 4; s < 7; ++s) fr.sections[s] = makeBypass();
                } else if (sp.arch == Arch::TrackingFifths) {
                    const float mults[7] = { 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f };
                    for (int s = 0; s < 7; ++s) fr.sections[s] = makePZ(root * mults[s], m ? 0.95f : 0.82f, root * mults[s] * 0.85f, 0.55f);
                } else if (sp.arch == Arch::TrackingChord) {
                    const float chord[5] = { 1.0f, 1.333f, 1.5f, 2.0f, 3.0f };
                    for (int s = 0; s < 5; ++s) fr.sections[s] = makePZ(root * chord[s] * (m ? 2.0f : 1.0f), t ? 0.75f : 0.94f, root * chord[s] * 0.8f, 0.60f);
                    fr.sections[5] = makePZ(f ? 12000.0f : 2400.0f, 0.55f);
                    fr.sections[6] = makeBypass();
                } else {
                    for (int s = 0; s < 6; ++s) {
                        const float pf = root * (s + 1) * (m ? 1.5f : 1.0f);
                        fr.sections[s] = makePZ(pf, t ? 0.95f : 0.86f, pf * 0.78f, 0.52f);
                    }
                    fr.sections[6] = makeBypass();
                }
            });
            break;
        }

        case Arch::ParaTrack1Band:
        case Arch::ParaTrackMulti:
        case Arch::OmniMetric: {
            cube.outputTrim = 0.74f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float fc = (m ? 6200.0f : 180.0f) * fTilt;
                const bool isPeak = (f != 0);
                const float r = t ? 0.76f : 0.94f;
                const int cnt = (sp.arch == Arch::ParaTrack1Band) ? 1 : 6;
                for (int s = 0; s < 7; ++s) {
                    if (s < cnt) {
                        const float pf = fc * std::pow(1.6f, static_cast<float>(s) * 0.55f);
                        fr.sections[s] = isPeak ? makePZ(pf, r, pf * 0.9f, 0.45f) : makePZ(pf, 0.48f, pf, r);
                    } else fr.sections[s] = makeBypass();
                }
            });
            break;
        }

        case Arch::HarmonicShifter:
        case Arch::HarmonicPhaser:
        case Arch::HarmonicWideBand: {
            cube.outputTrim = 0.68f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float root = (f ? 380.0f : 140.0f) * fTilt;
                const float mult = m ? 1.5f : 1.0f;
                const bool notch = (sp.arch == Arch::HarmonicWideBand && t == 0) || (sp.arch == Arch::HarmonicPhaser && t == 0);
                for (int s = 0; s < 7; ++s) {
                    const float pf = root * (s + (m ? 1 : 2)) * mult * (sp.arch == Arch::HarmonicWideBand ? 1.4f : 1.0f);
                    fr.sections[s] = notch ? makePZ(pf, 0.52f, pf * 1.05f, 0.95f) : makePZ(pf, 0.93f, pf * 0.80f, 0.55f);
                }
            });
            break;
        }

        case Arch::DistortionPoleCross:
        case Arch::DistortionAp:
        case Arch::DistortionTubeJam:
        case Arch::DistortionFeedback:
        case Arch::DistortionAllPole:
        case Arch::DistortionAllPole2: {
            cube.outputTrim = 0.72f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float fc = (f ? 2800.0f : 360.0f) * fTilt;
                const float r = std::clamp((m ? 0.975f : 0.88f) + (t ? 0.01f : 0.0f), 0.75f, 0.988f);
                fr.sections[0] = makePZ(fc, r, fc * (m ? 1.35f : 0.72f), 0.75f);
                fr.sections[1] = makePZ(fc * (m ? 1.9f : 2.6f), r * 0.98f, fc * 1.2f, 0.65f);
                fr.sections[2] = makePZ(t ? 8800.0f : 2200.0f, 0.72f);
                for (int s = 3; s < 7; ++s) fr.sections[s] = makeBypass();
            });
            break;
        }

        case Arch::HeadPan1:
        case Arch::HeadPan2: {
            cube.outputTrim = 0.78f;
            const bool right = (sp.arch == Arch::HeadPan2);
            for (int c = 0; c < 8; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const bool flip = right ? (f == 0) : (f != 0);
                const float earShelf = flip ? 4200.0f : 1850.0f;
                const float pinnaNotch = m ? 9500.0f : (flip ? 6800.0f : 5200.0f);
                fr.sections[0] = makePZ(earShelf, t ? 0.82f : 0.62f, pinnaNotch, 0.88f);
                fr.sections[1] = makePZ(m ? 11500.0f : 3200.0f, 0.78f, m ? 8000.0f : 2200.0f, 0.70f);
                for (int s = 2; s < 7; ++s) fr.sections[s] = makeBypass();
            });
            break;
        }

        case Arch::InstPiano:
        case Arch::InstClav:
        case Arch::InstString:
        case Arch::InstSwell:
        case Arch::InstMellotron:
        case Arch::InstGuitar:
        case Arch::InstWind:
        case Arch::InstBreath:
        case Arch::InstNoise:
        case Arch::InstClarinet:
        case Arch::InstPercussion:
        case Arch::InstCymbal:
        case Arch::InstChime: {
            cube.outputTrim = 0.70f;
            const float instPiano[4]   = { 220.0f, 880.0f, 2400.0f, 5200.0f };
            const float instClav[4]    = { 67.0f, 180.0f, 284.0f, 800.0f };
            const float instString[4]  = { 280.0f, 680.0f, 1600.0f, 3800.0f };
            const float instMello[4]   = { 400.0f, 1100.0f, 2500.0f, 4100.0f };
            const float instGuitar[4]  = { 110.0f, 440.0f, 1450.0f, 3400.0f };
            const float instWind[4]    = { 320.0f, 1000.0f, 2700.0f, 4900.0f };
            const float instClar[4]    = { 260.0f, 780.0f, 1300.0f, 2800.0f };
            const float instCym[5]     = { 100.0f, 300.0f, 400.0f, 900.0f, 1500.0f };
            const float instChime[5]   = { 540.0f, 1120.0f, 1890.0f, 3420.0f, 6100.0f };
            const float* body = instPiano;
            int cnt = 4;
            if (sp.arch == Arch::InstClav) body = instClav;
            else if (sp.arch == Arch::InstString || sp.arch == Arch::InstSwell) body = instString;
            else if (sp.arch == Arch::InstMellotron) body = instMello;
            else if (sp.arch == Arch::InstGuitar) body = instGuitar;
            else if (sp.arch == Arch::InstWind || sp.arch == Arch::InstBreath || sp.arch == Arch::InstNoise) body = instWind;
            else if (sp.arch == Arch::InstClarinet) body = instClar;
            else if (sp.arch == Arch::InstCymbal || sp.arch == Arch::InstPercussion) { body = instCym; cnt = 5; }
            else if (sp.arch == Arch::InstChime) { body = instChime; cnt = 5; }
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float shift = (f ? 1.55f : 0.80f) * fTilt * (m ? 1.18f : 1.0f);
                const float r = std::clamp((t ? 0.93f : 0.84f) + (m ? 0.03f : 0.0f) + rOff, 0.55f, 0.965f);
                fillPeaksFrame(fr, body, cnt, shift, r, 1.12f, 0.72f);
            });
            break;
        }

        case Arch::ComplexHPLP:
        case Arch::ComplexNotch:
        case Arch::ComplexBandAid:
        case Arch::ComplexWah:
        case Arch::ComplexBrass:
        case Arch::ComplexBell:
        case Arch::ComplexChord:
        case Arch::ComplexBend:
        case Arch::ComplexWidth:
        case Arch::ComplexSpeaker:
        case Arch::ComplexShifter:
        case Arch::CombSweep:
        case Arch::HarmonicPeaks:
        case Arch::OddEvenMorph:
        case Arch::MiscCableRing:
        case Arch::MiscClang:
        case Arch::MiscSpectra:
        case Arch::MiscWater:
        case Arch::MiscInvisible:
        case Arch::MiscWineGlass:
        case Arch::MiscSnake:
        case Arch::MiscAnalog:
        case Arch::MiscArpeggio:
        case Arch::MiscHeavy:
        case Arch::MiscNoiz:
        default: {
            cube.outputTrim = 0.68f;
            for (int c = 0; c < nCorners; ++c) setCorner(c, [&](ZPlaneFrame& fr, int f, int m, int t) {
                const float root = ((sp.f0 >= 40.0f && sp.f0 <= 3000.0f) ? sp.f0 : 220.0f) * (f ? 2.1f : 0.9f) * fTilt;
                const float r = std::clamp((m ? 0.945f : 0.82f) + (t ? 0.02f : 0.0f) + rOff, 0.52f, 0.972f);
                if (sp.arch == Arch::ComplexNotch || sp.arch == Arch::CombSweep) {
                    for (int s = 0; s < 6; ++s) {
                        const float nf = root * std::pow(1.75f, static_cast<float>(s) * 0.6f);
                        fr.sections[s] = makePZ(nf, 0.62f, nf * (m ? 1.15f : 0.95f), std::clamp(r + 0.03f, 0.6f, 0.985f));
                    }
                    fr.sections[6] = makeBypass();
                } else if (sp.arch == Arch::ComplexBell || sp.arch == Arch::MiscClang || sp.arch == Arch::MiscCableRing) {
                    const float inharm[6] = { 1.0f, 2.756f, 5.404f, 8.933f, 13.34f, 18.6f };
                    for (int s = 0; s < 6; ++s)
                        fr.sections[s] = makePZ(root * inharm[s] * (m ? 1.35f : 1.0f), r, root * inharm[s] * 0.88f, 0.58f);
                    fr.sections[6] = makeBypass();
                } else if (sp.arch == Arch::ComplexChord || sp.arch == Arch::MiscArpeggio) {
                    const float triad[6] = { 1.0f, 1.25f, 1.5f, 2.0f, 2.5f, 3.0f };
                    const float inv = m ? 1.25f : 1.0f;
                    for (int s = 0; s < 6; ++s)
                        fr.sections[s] = makePZ(root * triad[s] * inv, r, root * triad[s] * 0.85f, 0.55f);
                    fr.sections[6] = makeBypass();
                } else if (sp.arch == Arch::MiscInvisible) {
                    const float invF[5] = { 70.0f, 167.0f, 269.0f, 560.0f, 810.0f };
                    for (int s = 0; s < 5; ++s) {
                        const bool boost = ((s == 0 || s == 2) != (m != 0));
                        fr.sections[s] = boost ? makePZ(invF[s] * (f ? 4.0f : 1.0f), 0.90f, invF[s] * 0.8f, 0.35f)
                                               : makePZ(invF[s] * (f ? 4.0f : 1.0f), 0.45f, invF[s] * (f ? 4.0f : 1.0f), 0.90f);
                    }
                    fr.sections[5] = fr.sections[6] = makeBypass();
                } else {
                    // Rich multi-peak / anti-formant morphing resonator
                    const float mult = (t ? 1.618f : 1.414f) * (sp.arch == Arch::OddEvenMorph && m ? 1.33f : 1.0f);
                    for (int s = 0; s < 6; ++s) {
                        const float pf = root * (1.0f + s * mult * 0.65f);
                        const float zRat = (sp.arch == Arch::ComplexBandAid || sp.arch == Arch::ComplexHPLP) ? 0.62f : (m ? 1.18f : 0.84f);
                        fr.sections[s] = makePZ(pf, r, pf * zRat, std::clamp(0.68f + zOff, 0.3f, 0.94f));
                    }
                    fr.sections[6] = makeBypass();
                }
            });
            break;
        }
    }

    return cube;
}

} // namespace

void populateFull288FilterCatalog(std::vector<ZPlaneCube>& cubes) {
    cubes.clear();
    cubes.reserve(289);
    for (const auto& sp : kCatalog289)
        cubes.push_back(buildOne(sp));
}

} // namespace up94
