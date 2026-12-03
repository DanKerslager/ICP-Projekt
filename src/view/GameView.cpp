#include <array>
#include <cfloat>
#include <cmath>
#include <format>
#include <numbers>
#include <string>

#define IMGUI_DEFINE_MATH_OPERATORS // ImVec2 + ImVec2
#include <imgui.h>

#include "GameView.h"

namespace {
    constexpr double APPROACH = 1.5;     // seconds the outline takes to close in on the target
    constexpr float OUTLINE_START = 2.5f; // outline size at the start, relative to the target

    using Directions = std::array<float, 8>; // per Limb, degrees (see dir); -1 = unknown, not drawn

    Directions target_directions(const PoseDef& pose)
    {
        Directions d;
        d.fill(dir::DOWN); // limbs the pose does not check hang down
        for (const LimbRule& rule : pose.limbs)
            d[static_cast<int>(rule.limb)] = rule.direction;
        return d;
    }

    Directions player_directions(const BodyPose& body)
    {
        Directions d;
        for (int i = 0; i < static_cast<int>(d.size()); ++i)
            d[i] = limb_direction(body, static_cast<Limb>(i));
        return d;
    }

    // Stick figure, h = height, center = middle of the body.
    // Mirror view: the person's left side is on the screen left.
    void draw_figure(ImDrawList* draw, ImVec2 center, float h, const Directions& d, ImU32 color, float thickness)
    {
        auto at = [&](float x, float y) { return ImVec2(center.x + x * h, center.y + y * h); };

        // side: -1 = person's left (screen left), +1 = right; direction 0 = out, 90 = up
        auto chain = [&](ImVec2 root, Limb upper, Limb lower, float side, float upper_length, float lower_length) {
            auto toward = [&](ImVec2 from, float degrees, float length) {
                float a = degrees * std::numbers::pi_v<float> / 180.0f;
                return ImVec2(from.x + side * std::cos(a) * length * h, from.y - std::sin(a) * length * h);
            };
            float upper_dir = d[static_cast<int>(upper)];
            float lower_dir = d[static_cast<int>(lower)];
            if (upper_dir < 0.0f)
                return;
            ImVec2 joint = toward(root, upper_dir, upper_length);
            draw->AddLine(root, joint, color, thickness);
            if (lower_dir >= 0.0f)
                draw->AddLine(joint, toward(joint, lower_dir, lower_length), color, thickness);
        };

        // head, neck, shoulders, spine, hips
        draw->AddCircle(at(0.0f, -0.36f), 0.08f * h, color, 0, thickness);
        draw->AddLine(at(0.0f, -0.28f), at(0.0f, 0.08f), color, thickness);
        draw->AddLine(at(-0.1f, -0.22f), at(0.1f, -0.22f), color, thickness);
        draw->AddLine(at(-0.06f, 0.08f), at(0.06f, 0.08f), color, thickness);

        chain(at(-0.1f, -0.22f), Limb::LEFT_UPPER_ARM, Limb::LEFT_FOREARM, -1.0f, 0.15f, 0.14f);
        chain(at(0.1f, -0.22f), Limb::RIGHT_UPPER_ARM, Limb::RIGHT_FOREARM, 1.0f, 0.15f, 0.14f);
        chain(at(-0.06f, 0.08f), Limb::LEFT_THIGH, Limb::LEFT_SHIN, -1.0f, 0.2f, 0.2f);
        chain(at(0.06f, 0.08f), Limb::RIGHT_THIGH, Limb::RIGHT_SHIN, 1.0f, 0.2f, 0.2f);
    }

    void text_centered(ImDrawList* draw, const std::string& text, ImVec2 center, float size, ImU32 color)
    {
        ImFont* font = ImGui::GetFont();
        ImVec2 extent = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str());
        draw->AddText(font, size, ImVec2(center.x - extent.x / 2, center.y - extent.y / 2), color, text.c_str());
    }

    ImU32 with_alpha(ImU32 color, float alpha) // alpha 0..1
    {
        return (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha * 255.0f) << IM_COL32_A_SHIFT);
    }
}

void draw_game(const Game& game, const BodyPose& player, double time)
{
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    const ImU32 green = IM_COL32(80, 255, 120, 255);
    const ImU32 gold = IM_COL32(255, 210, 60, 255);
    const ImU32 cyan = IM_COL32(60, 200, 255, 255);
    const ImU32 red = IM_COL32(255, 70, 70, 255);

    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    ImVec2 window = ImGui::GetIO().DisplaySize;
    float h = window.y * 0.55f;
    float thickness = h * 0.025f;
    ImVec2 player_at(window.x * 0.3f, window.y * 0.55f);
    ImVec2 target_at(window.x * 0.7f, window.y * 0.55f);
    ImVec2 label_offset(0.0f, h * 0.58f);

    // player, green while in the target pose
    const Note* note = game.current_note();
    bool in_pose = note && match_pose(*note->pose, player) > 0.0f;
    draw_figure(draw, player_at, h, player_directions(player), in_pose ? green : white, thickness);
    text_centered(draw, "you", player_at + label_offset, 28.0f, white);

    // target with the outline closing in: outline on the figure = now
    if (note) {
        Directions target = target_directions(*note->pose);
        draw_figure(draw, target_at, h, target, gold, thickness);
        text_centered(draw, note->pose->name, target_at + label_offset, 28.0f, gold);

        double left = note->time - time; // seconds to the note
        if (left > 0.0 && left < APPROACH) {
            float t = static_cast<float>(left / APPROACH); // 1 -> 0
            draw_figure(draw, target_at, h * (1.0f + (OUTLINE_START - 1.0f) * t), target,
                with_alpha(white, 1.0f - t), thickness * 0.5f);
        }
    }

    // score, combo
    const Stats& stats = game.stats();
    draw->AddText(ImGui::GetFont(), 32.0f, ImVec2(20.0f, 20.0f), white, std::format("score {}", stats.score()).c_str());
    if (stats.combo > 1)
        draw->AddText(ImGui::GetFont(), 24.0f, ImVec2(20.0f, 58.0f), white, std::format("combo {}", stats.combo).c_str());

    // last grade fades out, results at the end
    ImVec2 top(window.x * 0.5f, window.y * 0.1f);
    if (game.finished()) {
        ImVec2 middle(window.x * 0.5f, window.y * 0.5f);
        draw->AddRectFilled(ImVec2(0.0f, middle.y - 70.0f), ImVec2(window.x, middle.y + 70.0f), IM_COL32(0, 0, 0, 200));
        text_centered(draw, std::format("score {}   max combo {}", stats.score(), stats.max_combo), middle - ImVec2(0.0f, 25.0f), 44.0f, gold);
        text_centered(draw, std::format("perfect {}   good {}   miss {}      [R] again", stats.perfect, stats.good, stats.miss),
            middle + ImVec2(0.0f, 30.0f), 26.0f, white);
    }
    else if (double since = time - stats.last_grade_time; stats.last_grade != Grade::NONE && since < 0.8) {
        float alpha = 1.0f - static_cast<float>(since / 0.8);
        switch (stats.last_grade) {
        case Grade::PERFECT: text_centered(draw, "PERFECT", top, 64.0f, with_alpha(gold, alpha)); break;
        case Grade::GOOD:    text_centered(draw, "GOOD", top, 64.0f, with_alpha(cyan, alpha)); break;
        default:             text_centered(draw, "MISS", top, 64.0f, with_alpha(red, alpha)); break;
        }
    }
}

void draw_debug(const BodyPose& player, double time)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 100.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("debug [D]", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Text("%.0f FPS   song %.2f s", ImGui::GetIO().Framerate, time);
    ImGui::Text("pose: %s", matched_poses(player).c_str());
    ImGui::Text("arms: %s", arm_directions(player).c_str());
    ImGui::End();
}
