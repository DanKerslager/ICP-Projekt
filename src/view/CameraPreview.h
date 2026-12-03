#pragma once

#include <GL/glew.h>
#include <opencv2/core.hpp>

#include "tracking/Types.h"

// Camera image with the tracked skeleton, mirrored, as a small preview in the top right window corner.
// Owns a GL texture: create after the GL context, destroy before it.
class CameraPreview {
public:
    CameraPreview() = default;
    ~CameraPreview();
    CameraPreview(const CameraPreview&) = delete;
    CameraPreview& operator=(const CameraPreview&) = delete;

    void update(const TrackingResult& result); // draws the skeleton and uploads the image
    void draw() const;                         // into the ImGui background draw list

private:
    cv::Mat image;      // reused between frames
    GLuint texture = 0; // created with the first image's size
};
