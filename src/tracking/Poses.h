#pragma once

#include <string>
#include <vector>

#include "Types.h"

// Simple, forgiving pose matching for a dance game: a pose is a few limb directions,
// checked on one BodyPose. Costs a few atan2 per pose.
//
// Directions are relative to the body side, so left and right limbs use the same numbers:
//   0 = out to the side, 90 = up, 180 = in (across the body), 270 = down.
// Left/right is the person's own. Assumes the person roughly faces the camera.
namespace dir {
    constexpr float OUT = 0.0f, UP_OUT = 45.0f, UP = 90.0f, UP_IN = 135.0f,
        IN = 180.0f, DOWN_IN = 225.0f, DOWN = 270.0f, DOWN_OUT = 315.0f;
}

enum class Limb {
    LEFT_UPPER_ARM, LEFT_FOREARM, RIGHT_UPPER_ARM, RIGHT_FOREARM,
    LEFT_THIGH, LEFT_SHIN, RIGHT_THIGH, RIGHT_SHIN,
};

struct LimbRule {
    Limb limb;
    float direction; // dir::...
};

struct PoseDef {
    std::string name;
    std::vector<LimbRule> limbs;
};

extern const std::vector<PoseDef> SAMPLE_POSES;

// 0 = not matched, otherwise how well (1 = every limb exactly in its direction).
// tolerance: how many degrees a limb may be off.
float match_pose(const PoseDef& pose, const BodyPose& body, float tolerance = 40.0f);

// degrees, 0 = out, 90 = up (see dir); -1 when an end point is not visible
float limb_direction(const BodyPose& body, Limb limb);

// debug display
std::string matched_poses(const BodyPose& body);  // matched sample poses with scores, e.g. "T 0.82  Y 0.10", or "-"
std::string arm_directions(const BodyPose& body); // e.g. "L 85 92  R 270 --": upper arm, forearm; -- = not visible
