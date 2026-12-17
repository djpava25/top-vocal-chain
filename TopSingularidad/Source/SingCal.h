#pragma once
// Generado por la calibracion de Top Singularidad con las mediciones de una referencia (no editar a mano).
namespace sing { namespace cal {
static constexpr int nk = 12; static constexpr float k0 = -66.0f, kStep = 6.0f;   // nudos (dBFS de la envolvente de cada banda)
static constexpr double x1 = 163.13, x2 = 2393.85;   // cortes de las tres bandas (fase lineal, pendientes de 24 dB/oct)
// ganancia de cada banda (dB) segun su nivel, para MASA 0 / 50 / 100 / 150 / 200 %
static constexpr float gain[5][3][nk] {
    { { 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f }, { 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f }, { 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f, 0.0000f } },
    { { 1.4528f, 1.4549f, 1.4534f, 1.4498f, 1.4504f, 1.4655f, 1.4677f, 1.4091f, 1.2445f, 0.9719f, 0.6498f, 0.3277f }, { 1.7209f, 1.8654f, 2.0093f, 2.0978f, 2.1027f, 2.0018f, 1.7552f, 1.3397f, 0.7582f, 0.0402f, -0.7425f, -1.5251f }, { 0.2038f, 0.3456f, 0.5026f, 0.6159f, 0.6811f, 0.7237f, 0.7543f, 0.7340f, 0.5470f, 0.0444f, -0.7787f, -1.6019f } },
    { { 2.7760f, 2.7911f, 2.8027f, 2.8153f, 2.8343f, 2.8566f, 2.8401f, 2.7090f, 2.3800f, 1.8466f, 1.2226f, 0.5987f }, { 3.5539f, 3.6156f, 3.6822f, 3.7203f, 3.6875f, 3.5206f, 3.1184f, 2.4057f, 1.3545f, 0.0098f, -1.4784f, -2.9667f }, { 0.8044f, 0.8504f, 0.9101f, 0.9621f, 1.0094f, 1.0707f, 1.1310f, 1.0955f, 0.7383f, -0.2130f, -1.7537f, -3.2944f } },
    { { 3.4430f, 3.4589f, 3.4720f, 3.4873f, 3.5102f, 3.5343f, 3.5102f, 3.3487f, 2.9551f, 2.3279f, 1.6030f, 0.8781f }, { 4.9270f, 5.0028f, 5.0815f, 5.1260f, 5.0860f, 4.8819f, 4.3790f, 3.4702f, 2.1081f, 0.3497f, -1.5988f, -3.5474f }, { 1.8334f, 1.8822f, 1.9432f, 1.9972f, 2.0516f, 2.1293f, 2.2078f, 2.1628f, 1.7009f, 0.4667f, -1.5365f, -3.5397f } },
    { { 4.0705f, 4.0843f, 4.0958f, 4.1080f, 4.1227f, 4.1300f, 4.0867f, 3.9208f, 3.5766f, 3.1030f, 2.6295f, 2.1559f }, { 6.1106f, 6.1965f, 6.2842f, 6.3344f, 6.2913f, 6.0618f, 5.4819f, 4.4114f, 2.7772f, 0.6492f, -1.7125f, -4.0743f }, { 2.7556f, 2.8058f, 2.8670f, 2.9223f, 2.9826f, 3.0753f, 3.1697f, 3.1143f, 2.5548f, 1.0666f, -1.3359f, -3.7385f } },
};
// EQ: graves = estante en 180 Hz, cuerpo = campana en 637 Hz (Q 0.5), aire = estante en 10 kHz; +/-6 dB
static constexpr double lowHz = 179.97, midHz = 637.0, midQ = 0.4992, highHz = 9993.0, shelfS = 0.978;
}} // namespace sing::cal
