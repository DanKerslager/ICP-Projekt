#include <algorithm>
#include <array>
#include <cmath>
#include <format>

#include <opencv2/core.hpp>

#include "Poses.h"

using enum Limb;
using namespace dir;

const std::vector<PoseDef> SAMPLE_POSES = {
    { "rest",     { {LEFT_UPPER_ARM, DOWN},     {LEFT_FOREARM, DOWN},     {RIGHT_UPPER_ARM, DOWN},     {RIGHT_FOREARM, DOWN} } },
    { "T",        { {LEFT_UPPER_ARM, OUT},      {LEFT_FOREARM, OUT},      {RIGHT_UPPER_ARM, OUT},      {RIGHT_FOREARM, OUT} } },
    { "Y",        { {LEFT_UPPER_ARM, UP_OUT},   {LEFT_FOREARM, UP_OUT},   {RIGHT_UPPER_ARM, UP_OUT},   {RIGHT_FOREARM, UP_OUT} } },
    { "left up",  { {LEFT_UPPER_ARM, UP},       {LEFT_FOREARM, UP},       {RIGHT_UPPER_ARM, DOWN},     {RIGHT_FOREARM, DOWN} } },
    { "right up", { {LEFT_UPPER_ARM, DOWN},     {LEFT_FOREARM, DOWN},     {RIGHT_UPPER_ARM, UP},       {RIGHT_FOREARM, UP} } },
    { "disco left",  { {LEFT_UPPER_ARM, UP_OUT},   {LEFT_FOREARM, UP_OUT},  {RIGHT_UPPER_ARM, DOWN_OUT}, {RIGHT_FOREARM, DOWN_IN} } },
    { "disco right", { {LEFT_UPPER_ARM, DOWN_OUT}, {LEFT_FOREARM, DOWN_IN}, {RIGHT_UPPER_ARM, UP_OUT},   {RIGHT_FOREARM, UP_OUT} } },
    { "hips",     { {LEFT_UPPER_ARM, DOWN_OUT}, {LEFT_FOREARM, DOWN_IN},  {RIGHT_UPPER_ARM, DOWN_OUT}, {RIGHT_FOREARM, DOWN_IN} } },
    { "goalpost", { {LEFT_UPPER_ARM, OUT},      {LEFT_FOREARM, UP},       {RIGHT_UPPER_ARM, OUT},      {RIGHT_FOREARM, UP} } },
};

namespace {
    struct LimbPoints {
        int from, to;
        bool left; // person's left side
    };

    // in Limb order
    constexpr std::array<LimbPoints, 8> LIMB_POINTS{ {
        { body::LEFT_SHOULDER,  body::LEFT_ELBOW,  true },
        { body::LEFT_ELBOW,     body::LEFT_WRIST,  true },
        { body::RIGHT_SHOULDER, body::RIGHT_ELBOW, false },
        { body::RIGHT_ELBOW,    body::RIGHT_WRIST, false },
        { body::LEFT_HIP,       body::LEFT_KNEE,   true },
        { body::LEFT_KNEE,      body::LEFT_ANKLE,  true },
        { body::RIGHT_HIP,      body::RIGHT_KNEE,  false },
        { body::RIGHT_KNEE,     body::RIGHT_ANKLE, false },
    } };

    float angle_between(float a, float b)
    {
        return std::abs(std::remainder(a - b, 360.0f)); // wraps around: 350 vs 10 = 20
    }
}

float limb_direction(const BodyPose& body, Limb limb)
{
    auto [from, to, left] = LIMB_POINTS[static_cast<int>(limb)];
    const Keypoint& a = body.points[from];
    const Keypoint& b = body.points[to];
    if (!a.visible() || !b.visible())
        return -1.0f;
    cv::Point2f d = b.pos - a.pos;
    float out = left ? d.x : -d.x; // facing the camera, the person's left side is on the image right
    return cv::fastAtan2(-d.y, out); // image y goes down
}

float match_pose(const PoseDef& pose, const BodyPose& body, float tolerance)
{
    if (!body.valid)
        return 0.0f;

    // worst limb decides: the pose holds only when every limb is within tolerance
    float score = 1.0f;
    for (const LimbRule& rule : pose.limbs) {
        float direction = limb_direction(body, rule.limb);
        if (direction < 0.0f)
            return 0.0f;
        score = std::min(score, 1.0f - angle_between(direction, rule.direction) / tolerance);
    }
    return std::max(score, 0.0f);
}

std::string matched_poses(const BodyPose& body)
{
    std::string text;
    for (const PoseDef& pose : SAMPLE_POSES)
        if (float score = match_pose(pose, body); score > 0.0f)
            text += std::format("{} {:.2f}  ", pose.name, score);
    return text.empty() ? "-" : text;
}

std::string arm_directions(const BodyPose& body)
{
    auto angle = [&](Limb limb) {
        float direction = limb_direction(body, limb);
        return direction < 0.0f ? std::string("--") : std::format("{:.0f}", direction);
    };
    return std::format("L {} {}  R {} {}", angle(LEFT_UPPER_ARM), angle(LEFT_FOREARM), angle(RIGHT_UPPER_ARM), angle(RIGHT_FOREARM));
}
