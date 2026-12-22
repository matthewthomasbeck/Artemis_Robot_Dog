// Artemis Pico sensor machine.
//
// Boot brings up every row in the device table. The run loop is then Idle or
// Streaming. Both phases keep each sensor's latest sample. Streaming also
// transmits those samples on the clock, and a device that produced nothing
// new is sent again from that saved sample.
//
// The Pi chooses the clock. embedded/onboard sends `RATE <hz>` from its
// config (`RATE 60` checks and transmits every device 60 times a second).
// Until a RATE arrives, the clock is the highest native_hz in the table.
// `RATE AUTO` returns to that fallback. cfg::snap_period_ms is the policy's
// 50 Hz figure for the Pi to send; it is not this fallback.
//
// UART rows are drained on every pass. The hardware FIFO is 32 bytes, and a
// slow RATE would overflow it if those sensors were only touched on the tick.
// The ADS1115 is drained on every pass too: one read finishes one foot, and
// that conversion takes about 8 ms, so a 50 Hz SNAP tick cannot keep each
// foot at 32 Hz. The IMU is read when the clock fires. A new sensor is a
// poll function and a row. A sensor with its own line also sets emit; the
// others share SNAP.
//
// SNAP <ms> <seq> <ax_g> <ay_g> <az_g> <gx_dps> <gy_dps> <gz_dps> <temp_c>
//      <v0> <v1> <v2> <v3> <mask> <dist_cm> <strength> <tfl_temp_c>
// LDP  <ms> <94 hex chars>

#include "config.hpp"

#include "bus/i2c_bus.hpp"
#include "devices/ads1115.hpp"
#include "devices/imu.hpp"
#include "devices/ld19.hpp"
#include "devices/status.hpp"
#include "devices/tfluna.hpp"
#include "pico_light.hpp"
#include "protocol/line.hpp"
#include "protocol/snap.hpp"

#include "hardware/watchdog.h"
#include "pico/stdio_usb.h"
#include "pico/stdlib.h"

#include <cstdint>
#include <cstdio>

namespace {

// MPU6050 sample rate the driver is set up for.
constexpr unsigned kImuHz = 100;
// 128 SPS shared by the four foot channels.
constexpr unsigned kAdsChannels = 4;
constexpr unsigned kAdsHz = static_cast<unsigned>(cfg::ads_sps) / kAdsChannels;
// TF-Luna ships at 100 frames per second.
constexpr unsigned kTflunaHz = 100;
// 8N1 byte time. The head's revolution is 10 Hz; packets are this fast.
constexpr unsigned kLd19Hz = cfg::ld19_baud / (10u * static_cast<unsigned>(ld19::raw_bytes));
constexpr unsigned kRateMinHz = protocol::kRateMinHz;
constexpr unsigned kRateMaxHz = protocol::kRateMaxHz;

// One second at the lidar's packet rate, plus a few. A 1 Hz RATE still
// forwards every packet that arrived since the previous tick.
constexpr int kLd19Queue = static_cast<int>(kLd19Hz / kRateMinHz) + 8;
constexpr int kServiceBurst = 16;
constexpr uint32_t kNapUs = 200;

enum class Phase { Idle, Streaming };

enum class Update {
    OnTick,     // read when the clock fires
    EveryPass,  // drain between ticks
};

struct Device {
    const char* name;
    unsigned native_hz;
    Update update;
    bool (*init)(DevStatus&);
    bool (*poll)();
    void (*emit)(uint32_t ms);
    DevStatus status;
};

struct Sensors {
    protocol::Snap snap{};
    bool ads_fresh = false;
};

struct PacketQueue {
    ld19::Packet slots[kLd19Queue]{};
    int head = 0;
    int tail = 0;
    int count = 0;
    ld19::Packet last{};
    bool have_last = false;
};

Sensors g_sensors;
PacketQueue g_ld19;
Phase g_phase = Phase::Idle;
unsigned g_hz = 1;
bool g_hz_from_pi = false;
uint32_t g_period_us = 1000000;
uint32_t g_next_us = 0;
uint32_t g_seq = 0;
char g_line[80];
unsigned g_len = 0;

void push_ld19(const ld19::Packet& packet) {
    if (g_ld19.count == kLd19Queue) {
        g_ld19.tail = (g_ld19.tail + 1) % kLd19Queue;
        g_ld19.count -= 1;
    }
    g_ld19.slots[g_ld19.head] = packet;
    g_ld19.head = (g_ld19.head + 1) % kLd19Queue;
    g_ld19.count += 1;
    g_ld19.last = packet;
    g_ld19.have_last = true;
}

bool poll_imu() {
    imu::Sample sample;
    if (!imu::read(sample)) {
        return false;
    }
    protocol::Snap& snap = g_sensors.snap;
    snap.ax_g = sample.ax_g;
    snap.ay_g = sample.ay_g;
    snap.az_g = sample.az_g;
    snap.gx_dps = sample.gx_dps;
    snap.gy_dps = sample.gy_dps;
    snap.gz_dps = sample.gz_dps;
    snap.temp_c = sample.temp_c;
    return true;
}

bool poll_ads() {
    ads1115::Sample sample;
    if (!ads1115::read(sample)) {
        return false;
    }
    protocol::Snap& snap = g_sensors.snap;
    for (unsigned i = 0; i < kAdsChannels; ++i) {
        snap.volts[i] = sample.volts[i];
    }
    // One call finishes one channel. A snap can cover more than one call.
    snap.mask |= sample.mask;
    g_sensors.ads_fresh = true;
    return true;
}

bool poll_tfluna() {
    tfluna::Sample sample;
    if (!tfluna::poll(sample)) {
        return false;
    }
    g_sensors.snap.dist_cm = sample.dist_cm;
    g_sensors.snap.strength = sample.strength;
    g_sensors.snap.tfl_temp_c = sample.temp_c;
    return true;
}

bool poll_ld19() {
    ld19::Packet packet;
    if (!ld19::poll(packet)) {
        return false;
    }
    push_ld19(packet);
    return true;
}

void print_ldp(uint32_t ms, const ld19::Packet& packet) {
    char line[128];
    protocol::format_ldp(ms, packet.raw, ld19::raw_bytes, line, sizeof(line));
    if (line[0] != '\0') {
        std::fputs(line, stdout);
    }
}

void emit_ld19(uint32_t ms) {
    if (g_ld19.count == 0) {
        if (g_ld19.have_last) {
            print_ldp(ms, g_ld19.last);
        }
        return;
    }
    while (g_ld19.count > 0) {
        watchdog_update();
        print_ldp(ms, g_ld19.slots[g_ld19.tail]);
        g_ld19.tail = (g_ld19.tail + 1) % kLd19Queue;
        g_ld19.count -= 1;
    }
}

void print_snap(uint32_t ms) {
    const protocol::Snap& s = g_sensors.snap;
    // mask is "converted since the previous SNAP". A reread of old volts stays 0.
    const int mask = g_sensors.ads_fresh ? s.mask : 0;
    g_sensors.ads_fresh = false;
    g_sensors.snap.mask = 0;
    protocol::Snap out = s;
    out.mask = mask;
    char line[256];
    protocol::format_snap(out, ms, g_seq, line, sizeof(line));
    std::fputs(line, stdout);
    g_seq += 1;
}

// Add a sensor: one poll function above, and one row here.
// native_hz is that sensor's own rate. The fallback clock uses the maximum.
// emit is null when the sample rides inside SNAP.
Device g_devices[] = {
    {"imu", kImuHz, Update::OnTick, &imu::init, &poll_imu, nullptr, {}},
    {"ads1115", kAdsHz, Update::EveryPass, &ads1115::init, &poll_ads, nullptr, {}},
    {"tfluna", kTflunaHz, Update::EveryPass, &tfluna::init, &poll_tfluna, nullptr, {}},
    {"ld19", kLd19Hz, Update::EveryPass, &ld19::init, &poll_ld19, &emit_ld19, {}},
};

unsigned fastest_hz() {
    unsigned hz = kRateMinHz;
    for (const Device& dev : g_devices) {
        if (dev.native_hz > hz) {
            hz = dev.native_hz;
        }
    }
    return hz;
}

void apply_rate(unsigned hz, bool from_pi) {
    g_hz = hz;
    g_hz_from_pi = from_pi;
    g_period_us = 1000000u / hz;
    g_next_us = time_us_32();
}

void apply_base_rate() {
    apply_rate(fastest_hz(), false);
}

void print_rate() {
    char line[32];
    protocol::format_rate(g_hz, g_hz_from_pi, line, sizeof(line));
    std::fputs(line, stdout);
}

void print_status() {
    DevStatus rows[sizeof(g_devices) / sizeof(g_devices[0])];
    const int count = static_cast<int>(sizeof(g_devices) / sizeof(g_devices[0]));
    for (int i = 0; i < count; ++i) {
        rows[i] = g_devices[i].status;
        rows[i].name = g_devices[i].name;
    }
    char line[160];
    protocol::format_status(rows, count, line, sizeof(line));
    std::fputs(line, stdout);
}

void clear_samples() {
    g_sensors = Sensors{};
    g_ld19 = PacketQueue{};
    g_seq = 0;
}

void bring_up() {
    i2cbus::init();
    i2cbus::recover();
    clear_samples();
    for (Device& dev : g_devices) {
        watchdog_update();
        dev.status = {};
        dev.status.name = dev.name;
        const bool up = dev.init(dev.status);
        dev.status.name = dev.name;
        if (dev.status.state == DevState::NotStarted) {
            dev.status.state = up ? DevState::Ok : DevState::NotFound;
        }
    }
}

void poll_devices(Update when) {
    for (Device& dev : g_devices) {
        if (dev.update != when || dev.poll == nullptr || dev.status.state != DevState::Ok) {
            continue;
        }
        if (when == Update::EveryPass) {
            for (int n = 0; n < kServiceBurst; ++n) {
                if (!dev.poll()) {
                    break;
                }
            }
            continue;
        }
        dev.poll();
    }
}

void transmit(uint32_t ms) {
    print_snap(ms);
    for (Device& dev : g_devices) {
        if (dev.emit != nullptr) {
            dev.emit(ms);
        }
    }
}

// Both phases refresh the cache. Streaming is what gates the USB write.
// A closed port must not printf: the write would stall this loop.
void service(uint32_t now_us, bool transmit_enabled) {
    poll_devices(Update::EveryPass);
    if (static_cast<int32_t>(now_us - g_next_us) < 0) {
        return;
    }
    poll_devices(Update::OnTick);
    if (transmit_enabled && stdio_usb_connected()) {
        transmit(now_us / 1000u);
    }
    // Schedule from after the work. A slow printf then waits one period
    // instead of bursting a backlog of the same samples.
    g_next_us = time_us_32() + g_period_us;
}

void handle_line() {
    const protocol::Request request = protocol::parse_line(g_line);
    switch (request.command) {
        case protocol::Command::Ping:
            std::printf("PONG %s\n", cfg::version);
            break;
        case protocol::Command::Status:
            print_status();
            break;
        case protocol::Command::Init:
            bring_up();
            print_status();
            break;
        case protocol::Command::StreamOn:
            g_phase = Phase::Streaming;
            g_next_us = time_us_32();
            std::printf("STREAM on\n");
            break;
        case protocol::Command::StreamOff:
            g_phase = Phase::Idle;
            std::printf("STREAM off\n");
            break;
        case protocol::Command::RateQuery:
            print_rate();
            break;
        case protocol::Command::RateAuto:
            apply_base_rate();
            print_rate();
            break;
        case protocol::Command::RateSet:
            apply_rate(request.rate_hz, true);
            print_rate();
            break;
        case protocol::Command::RateBad:
            std::printf("ERR rate\n");
            break;
        case protocol::Command::Scan:
        case protocol::Command::Read:
        case protocol::Command::Unknown:
            if (g_line[0] != '\0') {
                std::printf("ERR unknown command\n");
            }
            break;
    }
}

void take_byte(int ch) {
    if (ch == '\n' || ch == '\r') {
        if (g_len == 0) {
            return;
        }
        g_line[g_len] = '\0';
        handle_line();
        g_len = 0;
        return;
    }
    if (ch < 32 || ch > 126) {
        g_len = 0;
        return;
    }
    if (g_len + 1 >= sizeof(g_line)) {
        g_len = 0;
        return;
    }
    g_line[g_len++] = static_cast<char>(ch);
}

void read_commands() {
    int ch = getchar_timeout_us(0);
    while (ch != PICO_ERROR_TIMEOUT) {
        take_byte(ch);
        ch = getchar_timeout_us(0);
    }
}

}  // namespace

int main() {
    stdio_init_all();
    pico_light::init();
    watchdog_enable(cfg::watchdog_ms, true);

    const absolute_time_t usb_deadline = make_timeout_time_ms(cfg::watchdog_ms);
    while (!stdio_usb_connected() && !time_reached(usb_deadline)) {
        watchdog_update();
        sleep_ms(10);
    }

    bring_up();
    apply_base_rate();
    std::printf("artemis pico %s\n", cfg::version);
    print_rate();
    print_status();

    while (true) {
        watchdog_update();
        pico_light::update();
        read_commands();
        const uint32_t now_us = time_us_32();
        switch (g_phase) {
            case Phase::Idle:
                service(now_us, false);
                break;
            case Phase::Streaming:
                service(now_us, true);
                break;
        }
        const int32_t slack = static_cast<int32_t>(g_next_us - time_us_32());
        if (slack > 0) {
            sleep_us(slack > static_cast<int32_t>(kNapUs) ? kNapUs : static_cast<uint32_t>(slack));
        }
    }
}
