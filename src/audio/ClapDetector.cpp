#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

#include <miniaudio.h>

#include "ClapDetector.h"

// A clap lasts only a few milliseconds: an RMS over an audio block would dilute it, so the peak counts.
// Like percussive onset detectors (high frequency content), the signal is high-passed first,
// removing hum, voice and bass.
namespace {
    constexpr float RATIO = 4.0f;          // a clap peak is this many times louder than the background peaks (12 dB)
    constexpr float HIGH_PASS_HZ = 1000.0f;
    constexpr auto REFRACTORY = std::chrono::milliseconds(120); // one clap rings a while; double claps are ~250 ms apart
    constexpr float METER_FALL = 0.9f;     // per block: the meter's level falls slowly to stay readable

    float to_db(float amplitude) { return 20.0f * std::log10(std::max(amplitude, 1e-6f)); }
    float to_amplitude(float db) { return std::pow(10.0f, db / 20.0f); }
}

ClapDetector::ClapDetector() : device(std::make_unique<ma_device>())
{
    ma_device_config config = ma_device_config_init(ma_device_type_capture);
    config.capture.format = ma_format_f32;
    config.capture.channels = 1;
    config.sampleRate = 0;                 // the device's own
    config.periodSizeInMilliseconds = 10;  // one block
    config.pUserData = this;
    config.dataCallback = [](ma_device* device, void*, const void* input, ma_uint32 frames) {
        static_cast<ClapDetector*>(device->pUserData)->process(static_cast<const float*>(input), frames);
    };

    if (ma_device_init(nullptr, &config, device.get()) != MA_SUCCESS)
        throw std::runtime_error("Can not open the microphone.");

    // one-pole high-pass: y[n] = a * (y[n-1] + x[n] - x[n-1])
    float rc = 1.0f / (2.0f * std::numbers::pi_v<float> * HIGH_PASS_HZ);
    high_pass = rc / (rc + 1.0f / device->sampleRate);

    if (ma_device_start(device.get()) != MA_SUCCESS) {
        ma_device_uninit(device.get());
        throw std::runtime_error("Can not start the microphone.");
    }
}

ClapDetector::~ClapDetector()
{
    ma_device_uninit(device.get()); // stops the audio thread first
}

std::vector<ClapDetector::Clock::time_point> ClapDetector::take_claps()
{
    std::scoped_lock lock(mutex);
    return std::exchange(claps, {});
}

float ClapDetector::level() const
{
    return to_db(meter);
}

float ClapDetector::threshold() const
{
    return to_db(std::max(to_amplitude(min_db_), background * RATIO));
}

void ClapDetector::process(const float* samples, unsigned frames)
{
    float peak = 0.0f;
    for (unsigned i = 0; i < frames; ++i) {
        filtered = high_pass * (filtered + samples[i] - previous);
        previous = samples[i];
        peak = std::max(peak, std::abs(filtered));
    }

    auto now = Clock::now();
    bool loud = to_db(peak) > threshold();
    if (loud && now - last_clap > REFRACTORY) {
        last_clap = now;
        std::scoped_lock lock(mutex);
        claps.push_back(now);
    }

    // background follows the usual peaks (~0.2 s), claps pull it up only a little
    float bg = background;
    background = bg + (peak - bg) * (loud ? 0.01f : 0.05f);
    meter = std::max(peak, meter * METER_FALL);
}
