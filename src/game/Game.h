#pragma once

#include <cstddef>
#include <vector>

#include <opencv2/core.hpp>

#include "Level.h"

enum class Grade { NONE, PERFECT, GOOD, MISS };

// Judges the player's poses against the notes of a level.
// Forgiving: a note is hit when its pose matches at any moment within WINDOW seconds of the note;
// the best match in that window decides the grade.
class Game {
public:
    static constexpr double WINDOW = 0.25;       // seconds before and after the note
    static constexpr float PERFECT_MATCH = 0.5f; // match_pose score; 0.5 = every limb within half the tolerance

    explicit Game(Level level);

    const std::string& song() const { return level.song; }
    void restart() { *this = Game(std::move(level)); } // fresh scoring, same level
    int score() const { return 300 * perfect + 100 * good; }

    // One tracking result, in order. time = song time when its frame was captured,
    // so the tracking delay does not count against the player.
    void add_pose(const BodyPose& body, double time);

    void draw_text(cv::Mat& view, double time) const; // debug overlay until the real visuals

private:
    Level level;
    std::vector<float> best;  // best pose match per note so far
    std::size_t judged = 0;   // notes before this index have a grade

    int combo = 0, max_combo = 0;
    int perfect = 0, good = 0, miss = 0;
    Grade last_grade = Grade::NONE;
    double last_grade_time = 0.0; // song time of the last grade, to show it for a moment

    void judge(std::size_t note, double time);
};
