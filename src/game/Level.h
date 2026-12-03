#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "tracking/Poses.h"

struct Note {
    double time;          // seconds from the song start
    const PoseDef* pose;  // into SAMPLE_POSES
};

// One song with its notes. JSON file:
// {
//   "song": "resources/music/x.wav",
//   "bpm": 120,
//   "offset": 0.0,                     // optional: seconds from the song start to beat 0
//   "notes": [ { "beat": 8, "pose": "T" }, ... ]
// }
struct Level {
    std::string song;
    double bpm = 120.0;
    double offset = 0.0;
    std::vector<Note> notes; // sorted by time

    double beat_at(double time) const { return (time - offset) * bpm / 60.0; }
    double time_at(double beat) const { return offset + beat * 60.0 / bpm; }
};

// throws on missing file, missing field, or unknown pose name
Level load_level(const std::filesystem::path& path);
