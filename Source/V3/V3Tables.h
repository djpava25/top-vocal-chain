// Generado a partir de las mediciones (no editar a mano). Valores a 48 kHz.
#pragma once
#include <vector>
namespace v3x {
enum { kPeak = 0, kHighShelf = 1, kHighPass = 3, kLowPass = 4, kHighPass1 = 5, kLowPass1 = 6 };
struct DynStage { float thr, ratio, knee, att, rel, det; };
struct DynMode { float hpF, hpQ, mk; DynStage a, b; bool lookahead; float eq[2][3]; float satBase, satSlope; };
constexpr int kNumDyn = 7;
constexpr float kLookaheadSec = 190.0f / 48000.0f;
inline const DynMode kDyn[kNumDyn] = {
    { 0.000f, 0.700f, 18.067f, { -31.069f, 2.3254f, 31.533f, 0.000173f, 0.15363f, 0.001974f }, { -24.988f, 3.1923f, 5.527f, 0.000201f, 0.11623f, 0.008728f }, false, { { 1000.0f, 0.000f, 1.000f }, { 1000.0f, 0.000f, 1.000f } }, -999.00f, 0.000f },   // Opto+FET
    { 114.147f, 1.282f, 18.070f, { -15.501f, 2.1560f, 25.724f, 0.000020f, 0.68066f, 0.000000f }, { -31.072f, 2.8573f, 5.418f, 0.000020f, 0.01194f, 0.000000f }, true, { { 1000.0f, 0.000f, 1.000f }, { 1000.0f, 0.000f, 1.000f } }, -999.00f, 0.000f },   // Smooth
    { 101.293f, 0.678f, 17.455f, { -23.178f, 4.0226f, 1.509f, 0.000238f, 0.03262f, 0.001775f }, { -30.021f, 2.3622f, 0.006f, 0.000260f, 0.07842f, 0.001559f }, false, { { 1000.0f, 0.000f, 1.000f }, { 1000.0f, 0.000f, 1.000f } }, -999.00f, 0.000f },   // VCA+FET
    { 139.378f, 0.727f, 18.889f, { -31.545f, 2.5712f, 41.100f, 0.000186f, 0.01483f, 0.015864f }, { -27.610f, 3.1947f, 0.088f, 0.002609f, 0.02843f, 0.010209f }, true, { { 80.7f, 4.670f, 0.457f }, { 4725.6f, -2.684f, 0.644f } }, -999.00f, 0.000f },   // Mobius
    { 0.000f, 0.700f, 13.594f, { -14.226f, 1.6617f, 8.411f, 0.000684f, 0.36398f, 0.041708f }, { -28.956f, 1.6223f, 35.754f, 0.000020f, 0.13718f, 0.002604f }, false, { { 1000.0f, 0.000f, 1.000f }, { 1000.0f, 0.000f, 1.000f } }, -999.00f, 0.000f },   // Vox Bus
    { 0.000f, 0.700f, 17.680f, { -38.943f, 1.9887f, 10.299f, 0.001131f, 0.06935f, 0.000000f }, { -23.061f, 2.9785f, 0.112f, 0.003325f, 0.69967f, 0.000000f }, false, { { 20.0f, 1.240f, 0.232f }, { 1251.0f, -0.384f, 0.758f } }, -61.90f, 1.510f },   // Tube+FET
    { 101.154f, 0.669f, 11.748f, { -21.689f, 1.4587f, 16.448f, 0.000483f, 0.00921f, 0.000000f }, { -23.504f, 1.9864f, 1.912f, 0.001891f, 0.03326f, 0.000000f }, false, { { 1000.0f, 0.000f, 1.000f }, { 1000.0f, 0.000f, 1.000f } }, -999.00f, 0.000f },   // FET
};
// COMP: 0, 25, 50, 100 %  (desplazamiento de umbrales en dB y makeup relativo al de 50 %)
inline const float kCompDA[4] { 60.0f, 14.90f, 0.0f, -12.32f };
inline const float kCompDB[4] { 60.0f, 13.14f, 0.0f, -20.99f };
inline const float kCompMk[4] { 0.0f, 0.4388f, 1.0f, 2.2905f };
// COLOR: 0 % = brillante, 100 % = oscuro (campanas f, dB, Q)
inline const float kColorBright[3][3] { { 241.0f, -2.75f, 0.99f }, { 11891.0f, 2.56f, 0.89f }, { 8418.0f, 0.40f, 0.26f } };
inline const float kColorDark[3][3] { { 237.0f, 3.55f, 0.36f }, { 13705.0f, -26.87f, 0.55f }, { 6785.0f, 6.03f, 0.46f } };
// DE-ESS (FOCUS = frecuencia del detector; medido con FOCUS minimo 3477 Hz, centro 8417 Hz, maximo 18154 Hz)
constexpr float kDsQ = 1.043f, kDsRatio = 2.776f, kDsAtt = 0.002900f, kDsRel = 0.01790f, kDsSplit = 0.1866f, kDsRange = 32.75f, kDsFocusScale = 0.8417f;
inline const float kDsThr[2] { -30.50f, -61.68f };   // DE-ESS 50 % y 100 %
constexpr float kDsFocusMin = 3477.5f, kDsFocusMid = 8416.6f, kDsFocusMax = 18154.1f;
struct ToneBand { int kind; float f, g, q; };
struct ToneMode { std::vector<ToneBand> fixed, lowPos, lowNeg, midPos, midNeg, highPos, highNeg; };
constexpr int kNumTone = 7;
inline const ToneMode kTone[kNumTone] = {
    { { { kHighPass, 35.9f, 0.000f, 0.708f } }, { { kPeak, 191.0f, 16.400f, 1.160f } }, { { kPeak, 191.0f, -16.400f, 1.160f } }, { { kPeak, 6405.0f, 11.800f, 0.250f }, { kPeak, 607.0f, -4.500f, 0.885f } }, { { kPeak, 6405.0f, -11.800f, 0.250f } }, { { kPeak, 15224.0f, 19.560f, 0.412f }, { kPeak, 19325.0f, -7.730f, 0.663f } }, { { kPeak, 15224.0f, -19.560f, 0.412f }, { kPeak, 19325.0f, 7.730f, 0.663f } } },   // Modern
    { {  }, { { kPeak, 355.8f, 12.204f, 0.450f } }, { { kPeak, 355.8f, -12.204f, 0.450f } }, { { kPeak, 2385.5f, 1.575f, 0.551f }, { kPeak, 697.0f, 0.004f, 1.155f } }, { { kPeak, 2385.5f, -1.575f, 0.551f }, { kPeak, 697.0f, -0.004f, 1.155f } }, { { kPeak, 8246.9f, 17.168f, 0.186f }, { kPeak, 20192.4f, -2.424f, 0.441f } }, { { kPeak, 8246.9f, -17.168f, 0.186f }, { kPeak, 20192.4f, 2.424f, 0.441f } } },   // Clear
    { {  }, { { kPeak, 315.8f, 13.251f, 0.137f } }, { { kPeak, 315.8f, -13.251f, 0.137f } }, { { kPeak, 3450.3f, 11.560f, 0.194f }, { kPeak, 1014.4f, -10.617f, 2.800f } }, { { kPeak, 3450.3f, -11.560f, 0.194f }, { kPeak, 1014.4f, 10.617f, 2.800f } }, { { kPeak, 12835.0f, 3.885f, 1.296f }, { kPeak, 12000.0f, -8.157f, 0.823f } }, { { kPeak, 12835.0f, -3.885f, 1.296f }, { kPeak, 12000.0f, 8.157f, 0.823f } } },   // Vintage
    { { { kPeak, 18135.0f, -0.140f, 0.240f } }, { { kPeak, 180.2f, 12.200f, 0.273f } }, { { kPeak, 180.2f, -12.200f, 0.273f } }, { { kPeak, 9000.0f, 18.469f, 0.182f }, { kPeak, 3329.3f, 2.381f, 0.394f } }, { { kPeak, 9000.0f, -18.469f, 0.182f }, { kPeak, 3329.3f, -2.381f, 0.394f } }, { { kPeak, 12853.9f, 2.162f, 0.450f }, { kPeak, 20171.4f, 8.158f, 0.326f } }, { { kPeak, 12853.9f, -2.162f, 0.450f }, { kPeak, 20171.4f, -8.158f, 0.326f } } },   // Brit Clean
    { { { kPeak, 211.0f, -1.160f, 1.000f } }, { { kPeak, 57.7f, 11.313f, 0.350f } }, { { kPeak, 57.7f, -11.313f, 0.350f } }, { { kPeak, 700.0f, 6.035f, 0.523f }, { kPeak, 2445.3f, -8.003f, 1.427f } }, { { kPeak, 700.0f, -6.035f, 0.523f }, { kPeak, 2445.3f, 8.003f, 1.427f } }, { { kPeak, 6126.9f, 14.691f, 0.261f }, { kPeak, 15835.7f, 5.303f, 0.334f } }, { { kPeak, 6126.9f, -14.691f, 0.261f }, { kPeak, 15835.7f, -5.303f, 0.334f } } },   // Vintage Tube
    { {  }, { { kPeak, 232.0f, 2.366f, 0.439f } }, { { kPeak, 232.0f, -2.366f, 0.439f } }, { { kPeak, 4835.7f, 14.033f, 0.795f }, { kPeak, 228.1f, 7.696f, 0.323f } }, { { kPeak, 4835.7f, -14.033f, 0.795f }, { kPeak, 228.1f, -7.696f, 0.323f } }, { { kPeak, 10204.2f, 15.947f, 1.019f }, { kPeak, 12166.9f, 0.001f, 4.649f } }, { { kPeak, 10204.2f, -15.947f, 1.019f }, { kPeak, 12166.9f, -0.001f, 4.649f } } },   // NYC
    { {  }, { { kPeak, 86.4f, 11.670f, 0.377f } }, { { kPeak, 86.4f, -11.670f, 0.377f } }, { { kPeak, 909.0f, 9.928f, 0.662f }, { kPeak, 874.6f, -12.588f, 2.591f } }, { { kPeak, 909.0f, -9.928f, 0.662f }, { kPeak, 874.6f, 12.588f, 2.591f } }, { { kPeak, 5895.9f, 11.399f, 0.264f }, { kPeak, 23376.7f, 24.607f, 1.927f } }, { { kPeak, 5895.9f, -11.399f, 0.264f }, { kPeak, 23376.7f, -24.607f, 1.927f } } },   // Shaper
};
inline const std::vector<ToneBand> kAir { { kHighShelf, 1174.0f, 24.130f, 0.402f }, { kPeak, 1431.0f, -16.880f, 0.608f }, { kPeak, 5360.0f, -4.740f, 0.959f }, { kPeak, 115.0f, 0.860f, 0.598f } };
} // namespace v3x
