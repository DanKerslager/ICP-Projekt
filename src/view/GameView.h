#pragma once

#include "game/Game.h"

// Draws the game into the ImGui background draw list (call between ImGui::NewFrame and ImGui::Render):
// left the player's figure, right the target pose with an outline closing in on it until the note time,
// score, combo and grades on top. Both figures use the same proportions, only limb directions differ.
void draw_game(const Game& game, const BodyPose& player, double time);

// small ImGui window with tracking numbers: matched poses, arm directions, FPS, song time
void draw_debug(const BodyPose& player, double time);
