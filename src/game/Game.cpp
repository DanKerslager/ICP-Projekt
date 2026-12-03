#include <algorithm>
#include <cmath>
#include <format>

#include <opencv2/imgproc.hpp>

#include "Game.h"

Game::Game(Level lvl) : level(std::move(lvl)), best(level.notes.size(), 0.0f)
{
}

void Game::add_pose(const BodyPose& body, double time)
{
    // notes whose window is over
    while (judged < level.notes.size() && level.notes[judged].time + WINDOW < time)
        judge(judged++, time);

    // notes whose window contains this moment (the rest are later)
    for (std::size_t i = judged; i < level.notes.size() && level.notes[i].time - WINDOW <= time; ++i)
        best[i] = std::max(best[i], match_pose(*level.notes[i].pose, body));
}

void Game::judge(std::size_t note, double time)
{
    if (best[note] >= PERFECT_MATCH) {
        last_grade = Grade::PERFECT;
        ++perfect;
    }
    else if (best[note] > 0.0f) {
        last_grade = Grade::GOOD;
        ++good;
    }
    else {
        last_grade = Grade::MISS;
        ++miss;
    }
    combo = last_grade == Grade::MISS ? 0 : combo + 1;
    max_combo = std::max(max_combo, combo);
    last_grade_time = time;
}

void Game::draw_text(cv::Mat& view, double time) const
{
    auto text = [&](const std::string& line, cv::Point at, double size, cv::Scalar color) {
        cv::putText(view, line, at, cv::FONT_HERSHEY_SIMPLEX, size, color, size > 1.0 ? 4 : 2);
    };
    const cv::Scalar green = CV_RGB(0, 255, 0);

    std::string next = "-";
    if (judged < level.notes.size()) {
        const Note& note = level.notes[judged];
        next = std::format("{} in {:.1f} s", note.pose->name, note.time - time);
    }
    text(std::format("song {:.1f} s  beat {:.0f}  next: {}", time, std::floor(level.beat_at(time)), next), { 10, 60 }, 0.8, green);
    text(std::format("score {}  combo {}", score(), combo), { 10, 90 }, 0.8, green);

    cv::Point center(view.cols / 2 - 150, view.rows / 2);
    if (judged == level.notes.size() && !level.notes.empty()) {
        text(std::format("score {}  max combo {}", score(), max_combo), center, 1.2, CV_RGB(255, 255, 0));
        text(std::format("perfect {}  good {}  miss {}   [R] again", perfect, good, miss), center + cv::Point(0, 50), 0.8, CV_RGB(255, 255, 0));
    }
    else if (last_grade != Grade::NONE && time - last_grade_time < 0.8) {
        switch (last_grade) {
        case Grade::PERFECT: text("PERFECT", center, 2.0, CV_RGB(255, 220, 0)); break;
        case Grade::GOOD:    text("GOOD", center, 2.0, CV_RGB(0, 200, 255)); break;
        default:             text("MISS", center, 2.0, CV_RGB(255, 60, 60)); break;
        }
    }
}
