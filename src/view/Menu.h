#pragma once

#include <vector>

#include "audio/ClapDetector.h"
#include "game/Level.h"

enum class MenuAction { NONE, PLAY, QUIT };

// Main menu: level list with details, Play and Quit, microphone loudness with the clap threshold to set.
// ImGui, call between Gui::begin_frame and Gui::end_frame.
// selected = index into levels, kept by the caller between frames; mic may be null (no microphone).
MenuAction draw_menu(const std::vector<Level>& levels, int& selected, ClapDetector* mic);
