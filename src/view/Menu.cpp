#include <algorithm>

#include <imgui.h>

#include "Menu.h"

namespace {
    constexpr float QUIETEST_DB = -60.0f; // left end of the meter and the slider
    constexpr float LOUDEST_DB = 0.0f;

    // loudness bar with a white mark at the threshold a clap must exceed
    void microphone(ClapDetector& mic)
    {
        auto fraction = [](float db) { return std::clamp((db - QUIETEST_DB) / (LOUDEST_DB - QUIETEST_DB), 0.0f, 1.0f); };
        ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::ProgressBar(fraction(mic.level()), ImVec2(-FLT_MIN, 0.0f), "");
        float x = at.x + ImGui::GetItemRectSize().x * fraction(mic.threshold());
        ImGui::GetWindowDrawList()->AddLine(ImVec2(x, at.y), ImVec2(x, ImGui::GetItemRectMax().y), IM_COL32_WHITE, 3.0f);

        float db = mic.min_db();
        ImGui::SetNextItemWidth(-FLT_MIN);
        if (ImGui::SliderFloat("##clap", &db, QUIETEST_DB, LOUDEST_DB, "clap above %.0f dB"))
            mic.set_min_db(db);
    }
}

MenuAction draw_menu(const std::vector<Level>& levels, int& selected, ClapDetector* mic)
{
    MenuAction action = MenuAction::NONE;

    ImVec2 window = ImGui::GetIO().DisplaySize;
    // left, above the bottom strip of GameView::draw_preview
    ImGui::SetNextWindowPos(ImVec2(window.x * 0.03f, window.y * 0.4f), ImGuiCond_Always, ImVec2(0.0f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(window.x * 0.38f, 0.0f));
    ImGui::Begin("menu", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::SetWindowFontScale(2.0f);

    ImGui::TextUnformatted("Pose Dance");
    ImGui::Separator();
    ImGui::TextUnformatted("Choose a level:");

    if (levels.empty()) {
        ImGui::TextDisabled("no levels in resources/levels");
    }
    else {
        // list: click selects, double click plays
        float height = ImGui::GetTextLineHeightWithSpacing() * 6.0f;
        if (ImGui::BeginListBox("##levels", ImVec2(-FLT_MIN, height))) {
            for (int i = 0; i < static_cast<int>(levels.size()); ++i) {
                if (ImGui::Selectable(levels[i].title.c_str(), i == selected, ImGuiSelectableFlags_AllowDoubleClick)) {
                    selected = i;
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                        action = MenuAction::PLAY;
                }
            }
            ImGui::EndListBox();
        }

        const Level& level = levels[selected];
        ImGui::Text("%.0f BPM   %zu notes   %.0f s", level.bpm, level.notes.size(), level.length());
    }

    ImGui::Spacing();
    ImGui::BeginDisabled(levels.empty());
    if (ImGui::Button("Play", ImVec2(160.0f, 0.0f)))
        action = MenuAction::PLAY;
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Quit", ImVec2(160.0f, 0.0f)))
        action = MenuAction::QUIT;

    ImGui::SetWindowFontScale(1.0f);
    ImGui::Spacing();
    ImGui::Separator();
    if (mic) {
        ImGui::TextWrapped("Microphone: clap, the bar must cross the white mark. Too many claps? Move it right.");
        microphone(*mic);
    }
    else {
        ImGui::TextDisabled("No microphone, claps are off.");
    }
    ImGui::Spacing();
    ImGui::TextWrapped("The level's poses glide along the bottom: try them, the one you match turns green, "
        "a clap too. In the game, be in the pose when the white outline reaches the gold figure "
        "and clap when a blue ball falls into the clap mark.");
    ImGui::TextDisabled("in game: [Esc] menu  [R] restart  [D] debug");
    ImGui::End();
    return action;
}
