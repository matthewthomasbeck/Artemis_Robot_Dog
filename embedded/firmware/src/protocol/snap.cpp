#include "protocol/snap.hpp"

#include <cstdio>

namespace protocol {

void format_snap(const Snap& snap, uint32_t ms, uint32_t seq, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    std::snprintf(
        out,
        out_len,
        "SNAP %lu %lu %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %d %d %d %.6f\n",
        static_cast<unsigned long>(ms),
        static_cast<unsigned long>(seq),
        static_cast<double>(snap.ax_g),
        static_cast<double>(snap.ay_g),
        static_cast<double>(snap.az_g),
        static_cast<double>(snap.gx_dps),
        static_cast<double>(snap.gy_dps),
        static_cast<double>(snap.gz_dps),
        static_cast<double>(snap.temp_c),
        static_cast<double>(snap.volts[0]),
        static_cast<double>(snap.volts[1]),
        static_cast<double>(snap.volts[2]),
        static_cast<double>(snap.volts[3]),
        snap.mask,
        snap.dist_cm,
        snap.strength,
        static_cast<double>(snap.tfl_temp_c));
}

void format_ldp(uint32_t ms, const uint8_t* raw, size_t raw_len, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return;
    }
    out[0] = '\0';
    if (raw == nullptr) {
        return;
    }

    static const char digits[] = "0123456789ABCDEF";
    const int prefix = std::snprintf(out, out_len, "LDP %lu ", static_cast<unsigned long>(ms));
    if (prefix < 0 || static_cast<size_t>(prefix) >= out_len) {
        out[0] = '\0';
        return;
    }

    size_t used = static_cast<size_t>(prefix);
    for (size_t i = 0; i < raw_len; ++i) {
        if (used + 2 >= out_len) {
            out[0] = '\0';
            return;
        }
        out[used++] = digits[raw[i] >> 4];
        out[used++] = digits[raw[i] & 0x0F];
    }
    if (used + 1 >= out_len) {
        out[0] = '\0';
        return;
    }
    out[used++] = '\n';
    out[used] = '\0';
}

}  // namespace protocol
