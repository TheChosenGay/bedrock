#include "ogl_texture2d.h"
#include <glad/glad.h>
#include <stb_image.h>

#include "log.h"


namespace brk {
#define GL_TEXTURE_SLOT(value) (GL_TEXTURE0 + (value))
    OpenGLTexture2D::OpenGLTexture2D(const unsigned char *data, int width, int height, int channels)
        : Texture2D(data, width, height, channels) {
        glGenTextures(1, &m_renderId);
        glBindTexture(GL_TEXTURE_2D, m_renderId);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    OpenGLTexture2D::OpenGLTexture2D(const std::string& filepath): Texture2D(filepath) {
        stbi_set_flip_vertically_on_load(1);
        int width = 0, height = 0, channels = 0;
        unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 4);
        if (!data) {
            BRK_CORE_ERROR("Failed to load texture: {}", filepath);
            m_renderId = 0;
            return;
        }
        m_width = width;
        m_height = height;
        m_channels = channels;

        glGenTextures(1, &m_renderId);
        glBindTexture(GL_TEXTURE_2D, m_renderId);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        stbi_image_free(data);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    void OpenGLTexture2D::Resize(int width, int height) {
        // 对同一个纹理对象重新分配存储，id 不变
        glBindTexture(GL_TEXTURE_2D, m_renderId);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        m_width = width;
        m_height = height;
    }

    void OpenGLTexture2D::Bind(int slot) {
        glActiveTexture(GL_TEXTURE_SLOT(slot));
        glBindTexture(GL_TEXTURE_2D, m_renderId);
    }

    void OpenGLTexture2D::Unbind() {
        glBindTexture(GL_TEXTURE_2D, 0);
    }
} 
