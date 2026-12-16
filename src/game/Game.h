#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "Level.h"

enum class Grade { NONE, PERFECT, GOOD, MISS };

struct Stats {
    int combo = 0, max_combo = 0;
    int perfect = 0, good = 0, miss = 0;
    Grade last_grade = Grade::NONE;
    double last_grade_time = 0.0; // song time of the last grade, to show it for a moment

    int score() const { return 300 * perfect + 100 * good; }
};

// Judges the player's poses and claps against the notes of a level.
// Forgiving: a pose note is hit when its pose matches at any moment within WINDOW seconds of the note,
// the best match in that window decides the grade. A clap note is hit by a clap within WINDOW,
// the closer to the note time the better.
class Game {
public:
    static constexpr double WINDOW = 0.25;       // seconds before and after the note
    static constexpr float PERFECT_MATCH = 0.5f; // match_pose score; 0.5 = every limb within half the tolerance

    explicit Game(Level level);

    const Level& level() const { return level_; }
    const std::string& song() const { return level_.song; }

    // One tracking result, in order. time = song time when its frame was captured,
    // so the tracking delay does not count against the player.
    void add_pose(const BodyPose& body, double time);
    void add_clap(double time); // song time of the clap

    std::span<const Note> upcoming() const { return std::span(level_.notes).subspan(judged); } // not judged yet
    const Note* current_note() const { return judged < level_.notes.size() ? &level_.notes[judged] : nullptr; } // next to judge
    bool finished() const { return !level_.notes.empty() && !current_note(); }
    const Stats& stats() const { return stats_; }

private:
    Level level_;
    std::vector<float> best; // best pose match per note so far
    std::size_t judged = 0;  // notes before this index have a grade
    Stats stats_;

    void judge(std::size_t note, double time);
};
