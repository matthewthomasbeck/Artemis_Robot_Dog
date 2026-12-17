#pragma once

#include <cstdint>
#include <string>

namespace artemis_mlx90640_driver
{

constexpr int kPixels = 768;
constexpr int kColumns = 32;
constexpr int kRows = 24;
constexpr int kEepromWords = 832;
constexpr int kFrameWords = 834;  // pixels, auxiliary, control register, subpage

// EEPROM calibration for one MLX90640. The unpack and the object-temperature
// equation are the ones in the Melexis MLX90640 datasheet.
struct Calibration
{
  int16_t k_vdd = 0;
  int16_t vdd_25 = 0;
  float kv_ptat = 0;
  float kt_ptat = 0;
  int16_t v_ptat_25 = 0;
  float alpha_ptat = 0;
  int16_t gain = 0;
  float tgc = 0;
  float cp_kv = 0;
  float cp_kta = 0;
  uint8_t resolution = 0;
  // Same encoding as the control-register pattern bit after it is shifted:
  // 0 or 128. Compared with that bit so a chess/interleaved mismatch still
  // applies the datasheet's pattern correction.
  uint8_t calibration_mode = 0;
  float ks_ta = 0;
  float ks_to[5] = {};
  int16_t ct[5] = {};
  uint16_t alpha[kPixels] = {};
  uint8_t alpha_scale = 0;
  int16_t offset[kPixels] = {};
  int8_t kta[kPixels] = {};
  uint8_t kta_scale = 0;
  int8_t kv[kPixels] = {};
  uint8_t kv_scale = 0;
  float cp_alpha[2] = {};
  int16_t cp_offset[2] = {};
  float il_chess[3] = {};
  uint16_t broken[5] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
  uint16_t outlier[5] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
  bool adjacent_bad = false;
  bool too_many_bad = false;
};

// Chess mode is the pattern this driver programs. Interleaved is row % 2.
inline int subpageOf(int pixel, bool chess)
{
  const int row_parity = (pixel / kColumns) & 1;
  if (!chess) {
    return row_parity;
  }
  return row_parity ^ (pixel & 1);
}

bool extractCalibration(const uint16_t ee[kEepromWords], Calibration & out, std::string & error);

float supplyVolts(const uint16_t frame[kFrameWords], const Calibration & cal);
float ambientCelsius(const uint16_t frame[kFrameWords], const Calibration & cal);

// Writes the pixels that belong to this subpage. Leaves every other pixel as it was.
void fillSubpage(
  const uint16_t frame[kFrameWords], const Calibration & cal, float emissivity,
  float reflected_c, float pixels[kPixels]);

// Fills broken and outlier pixels from their neighbours. `chess` selects which
// neighbours share a subpage.
void repairBadPixels(float pixels[kPixels], const Calibration & cal, bool chess);

// Signed tenths of a degree C, clamped to int16. The image buffer stores this
// little-endian so a temperature below 0 C still fits the contract's mono16.
int16_t tenthsCelsius(float celsius);

}  // namespace artemis_mlx90640_driver
