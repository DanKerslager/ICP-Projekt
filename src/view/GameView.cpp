#include <array>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>

#define IMGUI_DEFINE_MATH_OPERATORS // ImVec2 + ImVec2
#include <imgui.h>
#include <glm/gtc/matrix_transform.hpp>

#include "GameView.h"

namespace {
    constexpr double APPROACH = 1.5;      // seconds the outline takes to close in on the target
    constexpr float OUTLINE_START = 2.5f; // outline size at the start, relative to the target
    constexpr float BONE_RADIUS = 0.03f;  // figure height is about 1

    // figures stand side by side, the camera looks at them a little from above
    const glm::vec3 PLAYER_AT(-0.6f, 0.0f, 0.0f);
    const glm::vec3 TARGET_AT(0.6f, 0.0f, 0.0f);
    const glm::vec3 LABEL_OFFSET(0.0f, -0.62f, 0.0f);
    const glm::vec3 EYE(0.0f, 0.5f, 3.2f);

    const glm::vec4 WHITE(1.0f, 1.0f, 1.0f, 1.0f);
    const glm::vec4 GREEN(0.3f, 1.0f, 0.47f, 1.0f);
    const glm::vec4 GOLD(1.0f, 0.82f, 0.24f, 1.0f);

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

    // Stick figure in the plane z = center.z, about `scale` high, center = middle of the body.
    // Mirror view: the person's left side is on the screen left.
    void draw_figure(Renderer& r, glm::vec3 center, float scale, const Directions& d, glm::vec4 color, float radius)
    {
        auto at = [&](float x, float y) { return center + scale * glm::vec3(x, y, 0.0f); };
        auto bone = [&](glm::vec3 a, glm::vec3 b) {
            r.cylinder(a, b, radius, color);
            r.sphere(b, radius, color); // round joint
        };

        // side: -1 = person's left (screen left), +1 = right; direction 0 = out, 90 = up
        auto chain = [&](glm::vec3 root, Limb upper, Limb lower, float side, float upper_length, float lower_length) {
            auto toward = [&](glm::vec3 from, float degrees, float length) {
                float a = glm::radians(degrees);
                return from + scale * length * glm::vec3(side * std::cos(a), std::sin(a), 0.0f);
            };
            float upper_dir = d[static_cast<int>(upper)];
            float lower_dir = d[static_cast<int>(lower)];
            if (upper_dir < 0.0f)
                return;
            glm::vec3 joint = toward(root, upper_dir, upper_length);
            bone(root, joint);
            if (lower_dir >= 0.0f)
                bone(joint, toward(joint, lower_dir, lower_length));
        };

        // head, spine, shoulders, hips
        r.sphere(at(0.0f, 0.36f), 0.08f * scale, color);
        r.cylinder(at(0.0f, 0.28f), at(0.0f, -0.08f), radius, color);
        bone(at(0.1f, 0.22f), at(-0.1f, 0.22f));
        r.sphere(at(0.1f, 0.22f), radius, color);
        bone(at(0.06f, -0.08f), at(-0.06f, -0.08f));
        r.sphere(at(0.06f, -0.08f), radius, color);

        chain(at(-0.1f, 0.22f), Limb::LEFT_UPPER_ARM, Limb::LEFT_FOREARM, -1.0f, 0.15f, 0.14f);
        chain(at(0.1f, 0.22f), Limb::RIGHT_UPPER_ARM, Limb::RIGHT_FOREARM, 1.0f, 0.15f, 0.14f);
        chain(at(-0.06f, -0.08f), Limb::LEFT_THIGH, Limb::LEFT_SHIN, -1.0f, 0.2f, 0.2f);
        chain(at(0.06f, -0.08f), Limb::RIGHT_THIGH, Limb::RIGHT_SHIN, 1.0f, 0.2f, 0.2f);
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

void GameView::draw(const Game& game, const BodyPose& player, double time)
{
    ImVec2 window = ImGui::GetIO().DisplaySize;
    if (window.x <= 0.0f || window.y <= 0.0f) // minimized
        return;

    glm::mat4 projection = glm::perspective(glm::radians(35.0f), window.x / window.y, 0.1f, 20.0f);
    glm::mat4 view = glm::lookAt(EYE, glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    auto to_screen = [&](glm::vec3 p) { // ImGui coordinates: y goes down
        glm::vec3 s = glm::project(p, view, projection, glm::vec4(0.0f, 0.0f, window.x, window.y));
        return ImVec2(s.x, window.y - s.y);
    };

    // 3D figures: player green while in the target pose
    const Note* note = game.current_note();
    bool in_pose = note && match_pose(*note->pose, player) > 0.0f;
    renderer.begin(projection * view);
    draw_figure(renderer, PLAYER_AT, 1.0f, player_directions(player), in_pose ? GREEN : WHITE, BONE_RADIUS);
    if (note) {
        Directions target = target_directions(*note->pose);
        draw_figure(renderer, TARGET_AT, 1.0f, target, GOLD, BONE_RADIUS);

        // outline closing in on the target: on the figure = now
        double left = note->time - time; // seconds to the note
        if (left > 0.0 && left < APPROACH) {
            float t = static_cast<float>(left / APPROACH); // 1 -> 0
            renderer.set_transparent(true);
            draw_figure(renderer, TARGET_AT, 1.0f + (OUTLINE_START - 1.0f) * t, target,
                glm::vec4(1.0f, 1.0f, 1.0f, 1.0f - t), BONE_RADIUS * 0.4f);
        }
    }
    renderer.end();

    // text on top
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    const ImU32 gold = IM_COL32(255, 210, 60, 255);
    const ImU32 cyan = IM_COL32(60, 200, 255, 255);
    const ImU32 red = IM_COL32(255, 70, 70, 255);
    ImDrawList* draw = ImGui::GetForegroundDrawList();

    text_centered(draw, "you", to_screen(PLAYER_AT + LABEL_OFFSET), 28.0f, white);
    if (note)
        text_centered(draw, note->pose->name, to_screen(TARGET_AT + LABEL_OFFSET), 28.0f, gold);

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
