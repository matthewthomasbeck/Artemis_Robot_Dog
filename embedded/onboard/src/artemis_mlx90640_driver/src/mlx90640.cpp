#include "artemis_mlx90640_driver/mlx90640.hpp"

#include <algorithm>
#include <cmath>

namespace artemis_mlx90640_driver
{

namespace
{

constexpr float kScaleAlpha = 1.0e-6f;
constexpr uint16_t kStatusWord = 833;
constexpr uint16_t kControlWord = 832;
constexpr uint16_t kVddWord = 810;
constexpr uint16_t kPtatWord = 800;
constexpr uint16_t kVbeWord = 768;
constexpr uint16_t kGainWord = 778;
constexpr uint16_t kCpWord0 = 776;
constexpr uint16_t kCpWord1 = 808;

int nibble(uint16_t word, int which)
{
  return (word >> (which * 4)) & 0xF;
}

int signedNibble(uint16_t word, int which)
{
  int value = nibble(word, which);
  if (value > 7) {
    value -= 16;
  }
  return value;
}

int signed6(int value)
{
  if (value > 31) {
    value -= 64;
  }
  return value;
}

int signed10(int value)
{
  if (value > 511) {
    value -= 1024;
  }
  return value;
}

int8_t signed8(int byte)
{
  return static_cast<int8_t>(static_cast<uint8_t>(byte));
}

int scaled(int value, int shift)
{
  // A left shift of a negative EEPROM residual is undefined. Multiply instead.
  return value * (1 << shift);
}

float pow2(int shift)
{
  return static_cast<float>(std::ldexp(1.0, shift));
}

uint8_t fitScale(float max_abs, float limit)
{
  uint8_t scale = 0;
  if (!(max_abs > 0.0f) || !std::isfinite(max_abs)) {
    return 0;
  }
  while (max_abs < limit && scale < 30) {
    max_abs *= 2.0f;
    ++scale;
  }
  return scale;
}

int8_t storeInt8(float value)
{
  value += value < 0.0f ? -0.5f : 0.5f;
  if (value > 127.0f) {
    return 127;
  }
  if (value < -128.0f) {
    return -128;
  }
  return static_cast<int8_t>(value);
}

uint16_t storeUint16(float value)
{
  value += 0.5f;
  if (!(value > 0.0f)) {
    return 0;
  }
  if (value > 65535.0f) {
    return 65535;
  }
  return static_cast<uint16_t>(value);
}

int16_t raw(uint16_t word)
{
  return static_cast<int16_t>(word);
}

int patternOf(int pixel, int mode)
{
  return subpageOf(pixel, mode != 0);
}

int ilPattern(int pixel)
{
  return (pixel / kColumns) & 1;
}

int conversionPattern(int pixel)
{
  const int il = ilPattern(pixel);
  const int term = (pixel + 2) / 4 - (pixel + 3) / 4 + (pixel + 1) / 4 - pixel / 4;
  return term * (1 - 2 * il);
}

bool adjacent(uint16_t a, uint16_t b)
{
  const int row = (static_cast<int>(a) >> 5) - (static_cast<int>(b) >> 5);
  if (row <= -2 || row >= 2) {
    return false;
  }
  const int col = (a & 31) - (b & 31);
  return col > -2 && col < 2;
}

bool listed(uint16_t pixel, const uint16_t * ids)
{
  for (int i = 0; i < 5; ++i) {
    if (ids[i] == 0xFFFF) {
      break;
    }
    if (ids[i] == pixel) {
      return true;
    }
  }
  return false;
}

bool isBad(uint16_t pixel, const Calibration & cal)
{
  return listed(pixel, cal.broken) || listed(pixel, cal.outlier);
}

float median4(float v[4])
{
  for (int i = 0; i < 3; ++i) {
    for (int j = i + 1; j < 4; ++j) {
      if (v[j] < v[i]) {
        const float swap = v[i];
        v[i] = v[j];
        v[j] = swap;
      }
    }
  }
  return (v[1] + v[2]) / 2.0f;
}

void extractSupply(const uint16_t * ee, Calibration & out)
{
  const int8_t k = signed8(ee[51] >> 8);
  const int byte = ee[51] & 0xFF;
  out.k_vdd = static_cast<int16_t>(32 * k);
  out.vdd_25 = static_cast<int16_t>(((byte - 256) << 5) - 8192);
}

void extractPtat(const uint16_t * ee, Calibration & out)
{
  int kv = (ee[50] & 0xFC00) >> 10;
  if (kv > 31) {
    kv -= 64;
  }
  int kt = ee[50] & 0x03FF;
  if (kt > 511) {
    kt -= 1024;
  }
  out.kv_ptat = static_cast<float>(kv) / 4096.0f;
  out.kt_ptat = static_cast<float>(kt) / 8.0f;
  out.v_ptat_25 = static_cast<int16_t>(ee[49]);
  out.alpha_ptat = static_cast<float>(ee[16] & 0xF000) / pow2(14) + 8.0f;
}

void extractKsTo(const uint16_t * ee, Calibration & out)
{
  const int step = ((ee[63] & 0x3000) >> 12) * 10;
  out.ct[0] = -40;
  out.ct[1] = 0;
  out.ct[2] = static_cast<int16_t>(nibble(ee[63], 1) * step);
  out.ct[3] = static_cast<int16_t>(out.ct[2] + nibble(ee[63], 2) * step);
  out.ct[4] = 400;
  const int denom = 1 << (nibble(ee[63], 0) + 8);
  out.ks_to[0] = static_cast<float>(signed8(ee[61] & 0xFF)) / static_cast<float>(denom);
  out.ks_to[1] = static_cast<float>(signed8(ee[61] >> 8)) / static_cast<float>(denom);
  out.ks_to[2] = static_cast<float>(signed8(ee[62] & 0xFF)) / static_cast<float>(denom);
  out.ks_to[3] = static_cast<float>(signed8(ee[62] >> 8)) / static_cast<float>(denom);
  out.ks_to[4] = -0.0002f;
}

void extractCp(const uint16_t * ee, Calibration & out)
{
  const int alpha_scale = nibble(ee[32], 3) + 27;
  int offset0 = signed10(ee[58] & 0x03FF);
  int offset1 = signed6((ee[58] & 0xFC00) >> 10) + offset0;
  float alpha0 = static_cast<float>(signed10(ee[57] & 0x03FF)) / pow2(alpha_scale);
  const int alpha_delta = signed6((ee[57] & 0xFC00) >> 10);
  const float alpha1 = (1.0f + static_cast<float>(alpha_delta) / 128.0f) * alpha0;
  const int kta_scale = nibble(ee[56], 1) + 8;
  const int kv_scale = nibble(ee[56], 2);
  out.cp_kta = static_cast<float>(signed8(ee[59] & 0xFF)) / pow2(kta_scale);
  out.cp_kv = static_cast<float>(signed8(ee[59] >> 8)) / pow2(kv_scale);
  out.cp_alpha[0] = alpha0;
  out.cp_alpha[1] = alpha1;
  out.cp_offset[0] = static_cast<int16_t>(offset0);
  out.cp_offset[1] = static_cast<int16_t>(offset1);
}

void extractAlpha(const uint16_t * ee, Calibration & out)
{
  const int rem_scale = nibble(ee[32], 0);
  const int col_scale = nibble(ee[32], 1);
  const int row_scale = nibble(ee[32], 2);
  const int reference = ee[33];
  int row[kRows];
  int column[kColumns];
  for (int i = 0; i < 6; ++i) {
    for (int n = 0; n < 4; ++n) {
      row[i * 4 + n] = signedNibble(ee[34 + i], n);
    }
  }
  for (int i = 0; i < 8; ++i) {
    for (int n = 0; n < 4; ++n) {
      column[i * 4 + n] = signedNibble(ee[40 + i], n);
    }
  }

  float alpha[kPixels];
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kColumns; ++c) {
      const int p = r * kColumns + c;
      int residual = (ee[64 + p] & 0x03F0) >> 4;
      residual = scaled(signed6(residual), rem_scale);
      float value = static_cast<float>(
        reference + scaled(row[r], row_scale) + scaled(column[c], col_scale) + residual);
      value /= pow2(nibble(ee[32], 3) + 30);
      value -= out.tgc * (out.cp_alpha[0] + out.cp_alpha[1]) / 2.0f;
      alpha[p] = value == 0.0f ? 0.0f : kScaleAlpha / value;
    }
  }

  float max_alpha = alpha[0];
  for (int i = 1; i < kPixels; ++i) {
    if (alpha[i] > max_alpha) {
      max_alpha = alpha[i];
    }
  }
  out.alpha_scale = fitScale(max_alpha, 32767.4f);
  const float scale = pow2(out.alpha_scale);
  for (int i = 0; i < kPixels; ++i) {
    out.alpha[i] = storeUint16(alpha[i] * scale);
  }
}

void extractOffset(const uint16_t * ee, Calibration & out)
{
  const int rem_scale = nibble(ee[16], 0);
  const int col_scale = nibble(ee[16], 1);
  const int row_scale = nibble(ee[16], 2);
  const int reference = static_cast<int16_t>(ee[17]);
  int row[kRows];
  int column[kColumns];
  for (int i = 0; i < 6; ++i) {
    for (int n = 0; n < 4; ++n) {
      row[i * 4 + n] = signedNibble(ee[18 + i], n);
    }
  }
  for (int i = 0; i < 8; ++i) {
    for (int n = 0; n < 4; ++n) {
      column[i * 4 + n] = signedNibble(ee[24 + i], n);
    }
  }
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kColumns; ++c) {
      const int p = r * kColumns + c;
      int residual = signed6((ee[64 + p] & 0xFC00) >> 10);
      residual = scaled(residual, rem_scale);
      out.offset[p] = static_cast<int16_t>(
        reference + scaled(row[r], row_scale) + scaled(column[c], col_scale) + residual);
    }
  }
}

void extractKta(const uint16_t * ee, Calibration & out)
{
  const int8_t corner[4] = {
    signed8(ee[54] >> 8), signed8(ee[55] >> 8), signed8(ee[54] & 0xFF), signed8(ee[55] & 0xFF)};
  const int scale1 = nibble(ee[56], 1) + 8;
  const int scale2 = nibble(ee[56], 0);
  float kta[kPixels];
  float max_abs = 0;
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kColumns; ++c) {
      const int p = r * kColumns + c;
      const int split = 2 * ((p / 32) - (p / 64) * 2) + (p % 2);
      int residual = (ee[64 + p] & 0x000E) >> 1;
      if (residual > 3) {
        residual -= 8;
      }
      kta[p] = static_cast<float>(corner[split] + scaled(residual, scale2)) / pow2(scale1);
      max_abs = std::max(max_abs, std::fabs(kta[p]));
    }
  }
  out.kta_scale = fitScale(max_abs, 63.4f);
  const float scale = pow2(out.kta_scale);
  for (int i = 0; i < kPixels; ++i) {
    out.kta[i] = storeInt8(kta[i] * scale);
  }
}

void extractKv(const uint16_t * ee, Calibration & out)
{
  int corner[4];
  // Nibble order in the EEPROM word is not row-major: bits 15:12, 7:4, 11:8, 3:0.
  corner[0] = signedNibble(ee[52], 3);
  corner[1] = signedNibble(ee[52], 1);
  corner[2] = signedNibble(ee[52], 2);
  corner[3] = signedNibble(ee[52], 0);
  const int scale = nibble(ee[56], 2);
  float kv[kPixels];
  float max_abs = 0;
  for (int p = 0; p < kPixels; ++p) {
    const int split = 2 * ((p / 32) - (p / 64) * 2) + (p % 2);
    kv[p] = static_cast<float>(corner[split]) / pow2(scale);
    max_abs = std::max(max_abs, std::fabs(kv[p]));
  }
  out.kv_scale = fitScale(max_abs, 63.4f);
  const float stored = pow2(out.kv_scale);
  for (int i = 0; i < kPixels; ++i) {
    out.kv[i] = storeInt8(kv[i] * stored);
  }
}

void extractPattern(const uint16_t * ee, Calibration & out)
{
  uint8_t mode = static_cast<uint8_t>((ee[10] & 0x0800) >> 4);
  out.calibration_mode = static_cast<uint8_t>(mode ^ 0x80);
  float chess[3];
  chess[0] = static_cast<float>(signed6(ee[53] & 0x003F)) / 16.0f;
  int mid = (ee[53] & 0x07C0) >> 6;
  if (mid > 15) {
    mid -= 32;
  }
  chess[1] = static_cast<float>(mid) / 2.0f;
  int high = (ee[53] & 0xF800) >> 11;
  if (high > 15) {
    high -= 32;
  }
  chess[2] = static_cast<float>(high) / 8.0f;
  out.il_chess[0] = chess[0];
  out.il_chess[1] = chess[1];
  out.il_chess[2] = chess[2];
}

void extractBadPixels(const uint16_t * ee, Calibration & out)
{
  int broken = 0;
  int outlier = 0;
  for (int p = 0; p < kPixels && broken < 5 && outlier < 5; ++p) {
    if (ee[64 + p] == 0) {
      out.broken[broken++] = static_cast<uint16_t>(p);
    } else if ((ee[64 + p] & 0x0001) != 0) {
      out.outlier[outlier++] = static_cast<uint16_t>(p);
    }
  }
  out.too_many_bad = broken > 4 || outlier > 4 || (broken + outlier) > 4;
  const uint16_t * groups[2] = {out.broken, out.outlier};
  for (int g = 0; g < 2 && !out.adjacent_bad; ++g) {
    for (int i = 0; i < 5 && groups[g][i] != 0xFFFF && !out.adjacent_bad; ++i) {
      for (int j = i + 1; j < 5 && groups[g][j] != 0xFFFF; ++j) {
        if (adjacent(groups[g][i], groups[g][j])) {
          out.adjacent_bad = true;
        }
      }
    }
  }
  for (int i = 0; i < broken && !out.adjacent_bad; ++i) {
    for (int j = 0; j < outlier; ++j) {
      if (adjacent(out.broken[i], out.outlier[j])) {
        out.adjacent_bad = true;
      }
    }
  }
}

void repairChess(float * pixels, int index)
{
  const int row = index >> 5;
  const int col = index & 31;
  auto set = [&](int from) {
      if (std::isfinite(pixels[from])) {
        pixels[index] = pixels[from];
      }
    };
  if (row == 0) {
    if (col == 0) {
      set(33);
    } else if (col == 31) {
      set(62);
    } else if (std::isfinite(pixels[index + 31]) && std::isfinite(pixels[index + 33])) {
      pixels[index] = (pixels[index + 31] + pixels[index + 33]) / 2.0f;
    }
    return;
  }
  if (row == kRows - 1) {
    if (col == 0) {
      set(705);
    } else if (col == 31) {
      set(734);
    } else if (std::isfinite(pixels[index - 33]) && std::isfinite(pixels[index - 31])) {
      pixels[index] = (pixels[index - 33] + pixels[index - 31]) / 2.0f;
    }
    return;
  }
  if (col == 0) {
    if (std::isfinite(pixels[index - 31]) && std::isfinite(pixels[index + 33])) {
      pixels[index] = (pixels[index - 31] + pixels[index + 33]) / 2.0f;
    }
    return;
  }
  if (col == 31) {
    if (std::isfinite(pixels[index - 33]) && std::isfinite(pixels[index + 31])) {
      pixels[index] = (pixels[index - 33] + pixels[index + 31]) / 2.0f;
    }
    return;
  }
  float around[4] = {
    pixels[index - 33], pixels[index - 31], pixels[index + 31], pixels[index + 33]};
  if (std::isfinite(around[0]) && std::isfinite(around[1]) && std::isfinite(around[2]) &&
    std::isfinite(around[3]))
  {
    pixels[index] = median4(around);
  }
}

void repairInterleaved(float * pixels, int index, const Calibration & cal)
{
  const int col = index & 31;
  if (col == 0) {
    if (std::isfinite(pixels[index + 1])) {
      pixels[index] = pixels[index + 1];
    }
    return;
  }
  if (col == 31) {
    if (std::isfinite(pixels[index - 1])) {
      pixels[index] = pixels[index - 1];
    }
    return;
  }
  if (col == 1 || col == 30 || isBad(static_cast<uint16_t>(index - 2), cal) ||
    isBad(static_cast<uint16_t>(index + 2), cal))
  {
    if (std::isfinite(pixels[index - 1]) && std::isfinite(pixels[index + 1])) {
      pixels[index] = (pixels[index - 1] + pixels[index + 1]) / 2.0f;
    }
    return;
  }
  if (!std::isfinite(pixels[index - 1]) || !std::isfinite(pixels[index + 1]) ||
    !std::isfinite(pixels[index - 2]) || !std::isfinite(pixels[index + 2]))
  {
    return;
  }
  const float right = pixels[index + 1] - pixels[index + 2];
  const float left = pixels[index - 1] - pixels[index - 2];
  if (std::fabs(right) > std::fabs(left)) {
    pixels[index] = pixels[index - 1] + left;
  } else {
    pixels[index] = pixels[index + 1] + right;
  }
}

}  // namespace

bool extractCalibration(const uint16_t ee[kEepromWords], Calibration & out, std::string & error)
{
  if (!ee) {
    error = "no EEPROM";
    return false;
  }
  out = Calibration{};
  extractSupply(ee, out);
  extractPtat(ee, out);
  out.gain = static_cast<int16_t>(ee[48]);
  out.tgc = static_cast<float>(signed8(ee[60] & 0xFF)) / 32.0f;
  out.resolution = static_cast<uint8_t>((ee[56] & 0x3000) >> 12);
  out.ks_ta = static_cast<float>(signed8(ee[60] >> 8)) / 8192.0f;
  extractKsTo(ee, out);
  extractCp(ee, out);
  extractAlpha(ee, out);
  extractOffset(ee, out);
  extractKta(ee, out);
  extractKv(ee, out);
  extractPattern(ee, out);
  extractBadPixels(ee, out);
  if (out.k_vdd == 0 || out.kt_ptat == 0.0f) {
    error = "EEPROM supply or ambient slope is zero";
    return false;
  }
  error.clear();
  return true;
}

float supplyVolts(const uint16_t frame[kFrameWords], const Calibration & cal)
{
  const int resolution = (frame[kControlWord] & 0x0C00) >> 10;
  const float correction = pow2(cal.resolution) / pow2(resolution);
  return (correction * raw(frame[kVddWord]) - cal.vdd_25) / static_cast<float>(cal.k_vdd) + 3.3f;
}

float ambientCelsius(const uint16_t frame[kFrameWords], const Calibration & cal)
{
  const float vdd = supplyVolts(frame, cal);
  const float ptat = raw(frame[kPtatWord]);
  const float vbe = raw(frame[kVbeWord]);
  const float ptat_art = (ptat / (ptat * cal.alpha_ptat + vbe)) * pow2(18);
  const float compensated = ptat_art / (1.0f + cal.kv_ptat * (vdd - 3.3f)) - cal.v_ptat_25;
  return compensated / cal.kt_ptat + 25.0f;
}

void fillSubpage(
  const uint16_t frame[kFrameWords], const Calibration & cal, float emissivity,
  float reflected_c, float pixels[kPixels])
{
  if (!(emissivity > 0.0f) || raw(frame[kGainWord]) == 0) {
    return;
  }
  const float vdd = supplyVolts(frame, cal);
  const float ta = ambientCelsius(frame, cal);
  const float ta_k = ta + 273.15f;
  const float tr_k = reflected_c + 273.15f;
  const float ta4 = ta_k * ta_k * ta_k * ta_k;
  const float tr4 = tr_k * tr_k * tr_k * tr_k;
  const float ta_tr = tr4 - (tr4 - ta4) / emissivity;
  const int mode = (frame[kControlWord] & 0x1000) >> 5;
  const int subpage = frame[kStatusWord] & 1;
  const float gain = static_cast<float>(cal.gain) / static_cast<float>(raw(frame[kGainWord]));
  const float kta_scale = pow2(cal.kta_scale);
  const float kv_scale = pow2(cal.kv_scale);
  const float alpha_scale = pow2(cal.alpha_scale);

  float cp[2];
  cp[0] = raw(frame[kCpWord0]) * gain;
  cp[1] = raw(frame[kCpWord1]) * gain;
  const float cp_comp = (1.0f + cal.cp_kta * (ta - 25.0f)) * (1.0f + cal.cp_kv * (vdd - 3.3f));
  cp[0] -= cal.cp_offset[0] * cp_comp;
  if (mode == cal.calibration_mode) {
    cp[1] -= cal.cp_offset[1] * cp_comp;
  } else {
    cp[1] -= (cal.cp_offset[1] + cal.il_chess[0]) * cp_comp;
  }

  float alpha_corr[4] = {
    1.0f / (1.0f + cal.ks_to[0] * 40.0f),
    1.0f,
    1.0f + cal.ks_to[1] * static_cast<float>(cal.ct[2]),
    0.0f,
  };
  alpha_corr[3] = alpha_corr[2] * (1.0f + cal.ks_to[2] * static_cast<float>(cal.ct[3] - cal.ct[2]));

  for (int pixel = 0; pixel < kPixels; ++pixel) {
    if (patternOf(pixel, mode) != subpage) {
      continue;
    }
    const int il = ilPattern(pixel);
    float ir = raw(frame[pixel]) * gain;
    const float kta = static_cast<float>(cal.kta[pixel]) / kta_scale;
    const float kv = static_cast<float>(cal.kv[pixel]) / kv_scale;
    ir -= cal.offset[pixel] * (1.0f + kta * (ta - 25.0f)) * (1.0f + kv * (vdd - 3.3f));
    if (mode != cal.calibration_mode) {
      ir += cal.il_chess[2] * (2.0f * il - 1.0f) - cal.il_chess[1] * conversionPattern(pixel);
    }
    ir -= cal.tgc * cp[subpage];
    ir /= emissivity;

    if (cal.alpha[pixel] == 0) {
      continue;
    }
    float alpha = kScaleAlpha * alpha_scale / static_cast<float>(cal.alpha[pixel]);
    alpha *= 1.0f + cal.ks_ta * (ta - 25.0f);
    const float sx = std::sqrt(std::sqrt(
        alpha * alpha * alpha * (ir + alpha * ta_tr))) * cal.ks_to[1];
    float to = std::sqrt(std::sqrt(
        ir / (alpha * (1.0f - cal.ks_to[1] * 273.15f) + sx) + ta_tr)) - 273.15f;

    int range = 3;
    if (to < cal.ct[1]) {
      range = 0;
    } else if (to < cal.ct[2]) {
      range = 1;
    } else if (to < cal.ct[3]) {
      range = 2;
    }
    to = std::sqrt(std::sqrt(
        ir / (alpha * alpha_corr[range] * (1.0f + cal.ks_to[range] * (to - cal.ct[range]))) +
        ta_tr)) - 273.15f;
    pixels[pixel] = to;
  }
}

void repairBadPixels(float pixels[kPixels], const Calibration & cal, bool chess)
{
  const uint16_t * groups[2] = {cal.broken, cal.outlier};
  for (const uint16_t * group : groups) {
    for (int i = 0; i < 5 && group[i] != 0xFFFF; ++i) {
      if (chess) {
        repairChess(pixels, group[i]);
      } else {
        repairInterleaved(pixels, group[i], cal);
      }
    }
  }
}

int16_t tenthsCelsius(float celsius)
{
  if (!std::isfinite(celsius)) {
    return 0;
  }
  const long value = std::lround(static_cast<double>(celsius) * 10.0);
  if (value > 32767) {
    return 32767;
  }
  if (value < -32768) {
    return -32768;
  }
  return static_cast<int16_t>(value);
}

}  // namespace artemis_mlx90640_driver
