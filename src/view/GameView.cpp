#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <format>
#include <string>
#include <vector>

#define IMGUI_DEFINE_MATH_OPERATORS // ImVec2 + ImVec2
#include <imgui.h>
#include <glm/gtc/matrix_transform.hpp>

#include "GameView.h"

namespace {
    constexpr double APPROACH = 1.5;      // seconds the outline takes to close in on the target
    constexpr float OUTLINE_START = 2.5f; // outline size at the start, relative to the target
    constexpr float BONE_RADIUS = 0.03f;  // figure height is about 1
    constexpr float STRIP_SPACING = 1.3f; // menu: distance between the gliding poses
    constexpr float STRIP_SPEED = 0.5f;   // menu: how fast they glide, per second
    constexpr double CLAP_EFFECT = 0.6;   // seconds the "CLAP!" text shows after a clap
    constexpr float CLAP_RADIUS = 0.06f;  // falling clap ball
    constexpr float CLAP_HIT_Y = 0.15f;   // clap mark at chest height, where hands meet
    constexpr float CLAP_TOP_Y = 1.15f;   // claps start above the top of the window

    // figures stand side by side, the camera looks at them a little from above
    const glm::vec3 PLAYER_AT(-0.6f, 0.0f, 0.0f);
    const glm::vec3 TARGET_AT(0.6f, 0.0f, 0.0f);
    const glm::vec3 LABEL_OFFSET(0.0f, -0.62f, 0.0f);

    const glm::vec4 WHITE(1.0f, 1.0f, 1.0f, 1.0f);
    const glm::vec4 GREEN(0.3f, 1.0f, 0.47f, 1.0f);
    const glm::vec4 GOLD(1.0f, 0.82f, 0.24f, 1.0f);
    const glm::vec4 CYAN(0.24f, 0.78f, 1.0f, 1.0f);
    const ImU32 CYAN_TEXT = IM_COL32(60, 200, 255, 255);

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

    // Perspective camera looking a little from above at the box center +- half_extent (z = 0 plane),
    // drawing into a rectangle of the window (pos = top left, window units as in ImGui). Sets the GL viewport.
    // half_extent.x = 0: the width follows from the height and the rectangle's aspect.
    // fov = vertical field of view; small = little perspective distortion (for wide rectangles).
    class Camera {
    public:
        Camera(glm::vec2 pos, glm::vec2 size, glm::vec2 half_extent,
            glm::vec3 center = glm::vec3(0.0f, 0.05f, 0.0f), float fov_degrees = 35.0f)
            : window_height(ImGui::GetIO().DisplaySize.y), viewport(pos.x, window_height - pos.y - size.y, size.x, size.y)
        {
            const float FOV = glm::radians(fov_degrees);
            float aspect = size.y > 0.0f ? size.x / size.y : 1.0f;
            float tan_half = std::tan(FOV / 2.0f);
            float distance = std::max(half_extent.y / tan_half, half_extent.x / (tan_half * aspect));
            half_width_ = distance * tan_half * aspect;
            projection = glm::perspective(FOV, aspect, 0.1f, distance * 2.0f);
            view = glm::lookAt(center + glm::vec3(0.0f, 0.16f * distance, distance), center, glm::vec3(0.0f, 1.0f, 0.0f));
            set_viewport(viewport);
        }

        glm::mat4 view_projection() const { return projection * view; }
        float half_width() const { return half_width_; } // visible at z = 0

        ImVec2 to_screen(glm::vec3 p) const // ImGui coordinates: y goes down
        {
            glm::vec3 s = glm::project(p, view, projection, viewport);
            return ImVec2(s.x, window_height - s.y);
        }

        void restore_viewport() const // whole window
        {
            ImVec2 window = ImGui::GetIO().DisplaySize;
            set_viewport(glm::vec4(0.0f, 0.0f, window.x, window.y));
        }

    private:
        float window_height;
        glm::vec4 viewport; // window units, y from the bottom (GL)
        glm::mat4 projection, view;
        float half_width_ = 0.0f;

        static void set_viewport(glm::vec4 v) // window units -> framebuffer pixels
        {
            ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
            glViewport(int(v.x * scale.x), int(v.y * scale.y), int(v.z * scale.x), int(v.w * scale.y));
        }
    };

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

    // "CLAP!" growing, rising and fading out after a clap was heard
    void clap_effect(ImDrawList* draw, ImVec2 at, double since_clap)
    {
        if (since_clap >= CLAP_EFFECT)
            return;
        float t = static_cast<float>(since_clap / CLAP_EFFECT);
        text_centered(draw, "CLAP!", at - ImVec2(0.0f, 30.0f * t), 40.0f + 50.0f * t, with_alpha(CYAN_TEXT, 1.0f - t));
    }
}

void GameView::draw_scene(const BodyPose& player, const PoseDef* target, float outline,
    const std::vector<float>& claps, double since_clap)
{
    ImVec2 window = ImGui::GetIO().DisplaySize;
    Camera camera({ 0.0f, 0.0f }, { window.x, window.y }, { 1.15f, 1.0f });

    // player green while in the target pose
    bool in_pose = target && match_pose(*target, player) > 0.0f;
    renderer.begin(camera.view_projection());
    draw_figure(renderer, PLAYER_AT, 1.0f, player_directions(player), in_pose ? GREEN : WHITE, BONE_RADIUS);
    Directions directions = target ? target_directions(*target) : Directions{};
    if (target)
        draw_figure(renderer, TARGET_AT, 1.0f, directions, GOLD, BONE_RADIUS);
    for (float left : claps) // between the figures, down into the mark at the note time
        renderer.sphere(glm::vec3(0.0f, CLAP_HIT_Y + (CLAP_TOP_Y - CLAP_HIT_Y) * left / static_cast<float>(APPROACH), 0.0f), CLAP_RADIUS, CYAN);

    renderer.set_transparent(true);
    if (target && outline >= 0.0f)
        draw_figure(renderer, TARGET_AT, 1.0f + (OUTLINE_START - 1.0f) * outline, directions,
            glm::vec4(1.0f, 1.0f, 1.0f, 1.0f - outline), BONE_RADIUS * 0.4f);
    if (!claps.empty()) // the mark: a flat disc
        renderer.cylinder(glm::vec3(0.0f, CLAP_HIT_Y - 0.01f, 0.0f), glm::vec3(0.0f, CLAP_HIT_Y + 0.01f, 0.0f),
            CLAP_RADIUS * 1.8f, glm::vec4(1.0f, 1.0f, 1.0f, 0.35f));
    renderer.end();
    camera.restore_viewport();

    ImDrawList* draw = ImGui::GetForegroundDrawList();
    text_centered(draw, "you", camera.to_screen(PLAYER_AT + LABEL_OFFSET), 28.0f, IM_COL32(255, 255, 255, 255));
    if (target)
        text_centered(draw, target->name, camera.to_screen(TARGET_AT + LABEL_OFFSET), 28.0f, IM_COL32(255, 210, 60, 255));
    if (!claps.empty())
        text_centered(draw, "clap", camera.to_screen(glm::vec3(0.0f, CLAP_HIT_Y - 0.1f, 0.0f)), 22.0f, CYAN_TEXT);
    clap_effect(draw, camera.to_screen(PLAYER_AT + glm::vec3(0.0f, 0.62f, 0.0f)), since_clap);
}

void GameView::draw_preview(const Level& level, const BodyPose& player, double time, double since_clap)
{
    // each pose of the level once, in order of appearance; null = clap
    std::vector<const PoseDef*> poses;
    for (const Note& note : level.notes)
        if (std::ranges::find(poses, note.pose) == poses.end())
            poses.push_back(note.pose);
    ImVec2 window = ImGui::GetIO().DisplaySize;
    ImDrawList* draw = ImGui::GetForegroundDrawList();
    auto matches = [&](const PoseDef* pose) { return pose ? match_pose(*pose, player) > 0.0f : since_clap < CLAP_EFFECT; };

    // player right of the menu, green while in any of the level's poses
    {
        Camera camera({ window.x * 0.45f, window.y * 0.26f }, { window.x * 0.52f, window.y * 0.48f }, { 0.5f, 0.7f });
        bool in_pose = std::ranges::any_of(poses, matches);
        renderer.begin(camera.view_projection());
        draw_figure(renderer, glm::vec3(0.0f), 1.0f, player_directions(player), in_pose ? GREEN : WHITE, BONE_RADIUS);
        renderer.end();
        camera.restore_viewport();
        text_centered(draw, "you", camera.to_screen(LABEL_OFFSET), 28.0f, IM_COL32(255, 255, 255, 255));
        clap_effect(draw, camera.to_screen(glm::vec3(0.0f, 0.62f, 0.0f)), since_clap);
    }

    // the level's poses gliding left to right along the bottom, in a loop; the matched one green
    if (poses.empty())
        return;
    Camera camera({ 0.0f, window.y * 0.74f }, { window.x, window.y * 0.26f }, { 0.0f, 0.72f }, glm::vec3(0.0f, -0.1f, 0.0f), 10.0f);
    float span = poses.size() * STRIP_SPACING; // one round of all poses
    float shift = std::fmod(static_cast<float>(time) * STRIP_SPEED, span);
    float edge = camera.half_width() + STRIP_SPACING; // off screen beyond this
    std::vector<std::pair<glm::vec3, std::size_t>> placed; // position, pose index
    for (std::size_t i = 0; i < poses.size(); ++i)
        for (float x = std::fmod(i * STRIP_SPACING + shift, span) - edge; x < edge; x += span)
            placed.push_back({ glm::vec3(x, 0.0f, 0.0f), i });

    renderer.begin(camera.view_projection());
    for (auto [at, i] : placed) {
        if (poses[i])
            draw_figure(renderer, at, 1.0f, target_directions(*poses[i]), matches(poses[i]) ? GREEN : GOLD, BONE_RADIUS);
        else // clap: a ball like the falling ones in the game
            renderer.sphere(at + glm::vec3(0.0f, CLAP_HIT_Y, 0.0f), 2.0f * CLAP_RADIUS, matches(nullptr) ? GREEN : CYAN);
    }
    renderer.end();
    camera.restore_viewport();
    for (auto [at, i] : placed)
        text_centered(draw, poses[i] ? poses[i]->name : "clap", camera.to_screen(at + LABEL_OFFSET), 22.0f,
            matches(poses[i]) ? IM_COL32(80, 255, 120, 255) : poses[i] ? IM_COL32(255, 210, 60, 255) : CYAN_TEXT);
}

void GameView::draw(const Game& game, const BodyPose& player, double time, double countdown, double since_clap)
{
    ImVec2 window = ImGui::GetIO().DisplaySize;

    // target = the next pose, the outline closing in on it until its time (seconds left)
    auto upcoming = game.upcoming();
    auto next_pose = std::ranges::find_if(upcoming, &Note::pose);
    const PoseDef* target = next_pose != upcoming.end() ? next_pose->pose : nullptr;
    double left = target ? next_pose->time - time : 0.0;
    float outline = left > 0.0 && left < APPROACH ? static_cast<float>(left / APPROACH) : -1.0f;

    std::vector<float> claps;
    for (const Note& note : upcoming)
        if (!note.pose && note.time - time < APPROACH)
            claps.push_back(static_cast<float>(note.time - time));
    draw_scene(player, target, outline, claps, since_clap);

    // text on top
    const ImU32 white = IM_COL32(255, 255, 255, 255);
    const ImU32 gold = IM_COL32(255, 210, 60, 255);
    const ImU32 cyan = CYAN_TEXT;
    const ImU32 red = IM_COL32(255, 70, 70, 255);
    ImDrawList* draw = ImGui::GetForegroundDrawList();

    // 3, 2, 1, each fading out within its second
    if (countdown > 0.0) {
        float alpha = static_cast<float>(countdown - std::floor(countdown));
        text_centered(draw, std::format("{:.0f}", std::ceil(countdown)), ImVec2(window.x * 0.5f, window.y * 0.2f), 140.0f, with_alpha(white, alpha));
    }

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
        text_centered(draw, std::format("perfect {}   good {}   miss {}      [R] again   [Esc] menu", stats.perfect, stats.good, stats.miss),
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
