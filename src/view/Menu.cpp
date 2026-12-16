#include <imgui.h>

#include "Menu.h"

MenuAction draw_menu(const std::vector<Level>& levels, int& selected)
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
    ImGui::TextWrapped("The level's poses glide along the bottom: try them, the one you match turns green. "
        "In the game, be in the pose when the white outline reaches the gold figure.");
    ImGui::TextDisabled("in game: [Esc] menu  [R] restart  [D] debug");
    ImGui::End();
    return action;
}
