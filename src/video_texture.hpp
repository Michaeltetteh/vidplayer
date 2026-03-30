#pragma once

#include "glad/glad.h"
#include <cstdint>


class VideoTexture
{
public:
    VideoTexture()  = default;
    ~VideoTexture() { destroy(); }

    // Non-copyable
    VideoTexture(const VideoTexture&)            = delete;
    VideoTexture& operator=(const VideoTexture&) = delete;

    // Allocate (or reallocate) the texture for the given pixel dimensions.
    void allocate(int w, int h);

    // Upload a new RGB24 frame (must match dimensions passed to allocate()).
    void upload(const uint8_t* rgb_data);

    // Release the GL texture.
    void destroy();

    GLuint id()     const { return m_id; }
    int    width()  const { return m_w; }
    int    height() const { return m_h; }
    bool   valid()  const { return m_id != 0; }

private:
    GLuint m_id = 0;
    int    m_w  = 0;
    int    m_h  = 0;
};
