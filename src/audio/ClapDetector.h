#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <vector>

// miniaudio type; the big miniaudio.h is included only in the .cpp files
struct ma_device;

// Listens to the default microphone and detects claps: a sharp peak of the high frequencies
// well above the background noise and above an adjustable minimum (for microphones with noise
// suppression or a low gain). Runs on miniaudio's audio thread; the rest from any thread.
// Loudness is in dB of the high-passed peak: 0 = full scale, -60 = near silence.
class ClapDetector {
public:
    using Clock = std::chrono::steady_clock;

    ClapDetector(); // opens the microphone; throws std::runtime_error when there is none
    ~ClapDetector();
    ClapDetector(const ClapDetector&) = delete;
    ClapDetector& operator=(const ClapDetector&) = delete;

    std::vector<Clock::time_point> take_claps(); // detected since the last call, oldest first

    float level() const;     // recent peak loudness, falling slowly
    float threshold() const; // the loudness a clap must exceed now: min_db or louder above noise
    float min_db() const { return min_db_; }
    void set_min_db(float db) { min_db_ = db; }

private:
    std::unique_ptr<ma_device> device;

    std::mutex mutex;
    std::vector<Clock::time_point> claps; // guarded by mutex

    std::atomic<float> min_db_{ -30.0f };
    std::atomic<float> meter{ 0.0f };      // amplitude 0..1, for level()
    std::atomic<float> background{ 0.0f }; // slowly follows the usual peaks

    float high_pass = 0.0f;                 // filter coefficient, set before the audio thread starts
    float filtered = 0.0f, previous = 0.0f; // audio thread only: high-pass state
    Clock::time_point last_clap;            // audio thread only

    void process(const float* samples, unsigned frames); // audio thread
};
