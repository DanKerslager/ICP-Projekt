#include <algorithm>
#include <cmath>

#include "Game.h"

Game::Game(Level level) : level_(std::move(level)), best(level_.notes.size(), 0.0f)
{
}

void Game::add_pose(const BodyPose& body, double time)
{
    // notes whose window is over
    while (judged < level_.notes.size() && level_.notes[judged].time + WINDOW < time)
        judge(judged++, time);

    // notes whose window contains this moment (the rest are later)
    for (std::size_t i = judged; i < level_.notes.size() && level_.notes[i].time - WINDOW <= time; ++i)
        if (level_.notes[i].pose)
            best[i] = std::max(best[i], match_pose(*level_.notes[i].pose, body));
}

void Game::add_clap(double time)
{
    // the nearest clap note within its window that has no clap yet,
    // so the two claps of a double clap count for one note each
    float* nearest = nullptr;
    double distance = WINDOW;
    for (std::size_t i = judged; i < level_.notes.size(); ++i) {
        double d = std::abs(time - level_.notes[i].time);
        if (!level_.notes[i].pose && best[i] == 0.0f && d < distance) {
            nearest = &best[i];
            distance = d;
        }
    }
    if (nearest)
        *nearest = static_cast<float>(1.0 - distance / WINDOW);
}

void Game::judge(std::size_t note, double time)
{
    Stats& s = stats_;
    if (best[note] >= PERFECT_MATCH) {
        s.last_grade = Grade::PERFECT;
        ++s.perfect;
    }
    else if (best[note] > 0.0f) {
        s.last_grade = Grade::GOOD;
        ++s.good;
    }
    else {
        s.last_grade = Grade::MISS;
        ++s.miss;
    }
    s.combo = s.last_grade == Grade::MISS ? 0 : s.combo + 1;
    s.max_combo = std::max(s.max_combo, s.combo);
    s.last_grade_time = time;
}
