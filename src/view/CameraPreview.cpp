#include <imgui.h>
#include <opencv2/core.hpp>

#include "CameraPreview.h"
#include "tracking/Draw.h"

CameraPreview::~CameraPreview()
{
    if (texture)
        glDeleteTextures(1, &texture);
}

void CameraPreview::update(const TrackingResult& result)
{
    // mirrored, so the player sees themselves as in a mirror
    result.frame->image.copyTo(image);
    draw_poses(image, result);
    cv::flip(image, image, 1);

    if (!texture) {
        glCreateTextures(GL_TEXTURE_2D, 1, &texture);
        glTextureStorage2D(texture, 1, GL_RGBA8, image.cols, image.rows);
        glTextureParameteri(texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // BGR rows are not padded to 4 bytes
    glTextureSubImage2D(texture, 0, 0, 0, image.cols, image.rows, GL_BGR, GL_UNSIGNED_BYTE, image.data);
}

void CameraPreview::draw() const
{
    if (!texture)
        return;

    // top right corner, a quarter of the window width; image row 0 (top) is texture row 0 = uv y 0
    constexpr float margin = 10.0f;
    ImVec2 window = ImGui::GetIO().DisplaySize;
    float width = window.x * 0.25f;
    float height = width * image.rows / image.cols;
    ImVec2 top_left(window.x - width - margin, margin);
    ImVec2 bottom_right(window.x - margin, margin + height);
    ImGui::GetBackgroundDrawList()->AddImage(static_cast<ImTextureID>(texture), top_left, bottom_right);
}
