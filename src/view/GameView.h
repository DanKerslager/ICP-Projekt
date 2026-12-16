#pragma once

#include <vector>

#include "game/Game.h"
#include "render/Renderer.h"

// Draws the game: left the player's figure, right the target pose with an outline closing in on it
// until the note time, between them claps falling into a mark at their note time; all in 3D from
// spheres and cylinders; score, combo and grades as ImGui text on top.
// Both figures use the same proportions, only limb directions differ.
// Needs a GL context; call the draw functions between Gui::begin_frame and Gui::end_frame.
class GameView {
public:
    // whole window; countdown = seconds until the song starts, 0 = playing;
    // since_clap = seconds since the microphone heard a clap (shows "CLAP!")
    void draw(const Game& game, const BodyPose& player, double time, double countdown, double since_clap);

    // menu tutorial around the menu panel (left): the player's figure on the right,
    // the level's poses (and a clap) gliding along the bottom; whatever the player matches is green
    void draw_preview(const Level& level, const BodyPose& player, double time, double since_clap);

private:
    Renderer renderer;

    // game: player and target side by side over the whole window;
    // target may be null; outline: 1 = far away .. 0 = on the target, < 0 = none;
    // claps = seconds to each clap note within APPROACH (balls falling into a mark)
    void draw_scene(const BodyPose& player, const PoseDef* target, float outline,
        const std::vector<float>& claps, double since_clap);
};

// small ImGui window with tracking numbers: matched poses, arm directions, FPS, song time
void draw_debug(const BodyPose& player, double time);
