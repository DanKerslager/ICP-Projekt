#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "tracking/Poses.h"

struct Note {
    double time;          // seconds from the song start
    const PoseDef* pose;  // into SAMPLE_POSES; null = a clap
};

// One song with its notes. JSON file:
// {
//   "title": "Metronome",              // optional: file name without extension
//   "song": "resources/music/x.wav",
//   "bpm": 120,
//   "offset": 0.0,                     // optional: seconds from the song start to beat 0
//   "notes": [ { "beat": 8, "pose": "T" }, { "beat": 10, "pose": "clap" }, ... ]
// }
// A note may repeat: "count": 2 (default 1), "every": 0.5 beats (default), e.g. a double clap.
struct Level {
    std::string title;
    std::string song;
    double bpm = 120.0;
    double offset = 0.0;
    std::vector<Note> notes; // sorted by time

    double beat_at(double time) const { return (time - offset) * bpm / 60.0; }
    double time_at(double beat) const { return offset + beat * 60.0 / bpm; }
    double length() const { return notes.empty() ? 0.0 : notes.back().time; } // seconds to the last note
};

// throws on missing file, missing field, or unknown pose name
Level load_level(const std::filesystem::path& path);

// every *.json in dir, sorted by file name; a broken level is reported to std::cerr and skipped
std::vector<Level> load_levels(const std::filesystem::path& dir);
