#include "video_texture.hpp"

void VideoTexture::allocate(int w, int h)
{
    if (m_id)
        glDeleteTextures(1, &m_id);

    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,     GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,     GL_CLAMP_TO_EDGE);

    m_w = w;
    m_h = h;

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, m_w, m_h,
                 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void VideoTexture::upload(const uint8_t* rgb_data)
{
    if (!m_id || !rgb_data) return;
    glBindTexture(GL_TEXTURE_2D, m_id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0,
                    0, 0, m_w, m_h,
                    GL_RGB, GL_UNSIGNED_BYTE, rgb_data);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void VideoTexture::destroy()
{
    if (m_id)
    {
        glDeleteTextures(1, &m_id);
        m_id = 0;
        m_w  = 0;
        m_h  = 0;
    }
}
