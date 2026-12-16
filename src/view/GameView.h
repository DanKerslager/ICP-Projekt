#pragma once

#include "game/Game.h"
#include "render/Renderer.h"

// Draws the game: left the player's figure, right the target pose with an outline closing in on it
// until the note time, both in 3D from spheres and cylinders; score, combo and grades as ImGui text on top.
// Both figures use the same proportions, only limb directions differ.
// Needs a GL context; call draw between Gui::begin_frame and Gui::end_frame.
class GameView {
public:
    void draw(const Game& game, const BodyPose& player, double time);

private:
    Renderer renderer;
};

// small ImGui window with tracking numbers: matched poses, arm directions, FPS, song time
void draw_debug(const BodyPose& player, double time);
