#include "framebuffer.h"
#include "api.h"
#include "platform/opengl/ogl_framebuffer.h"


namespace brk {
    FrameBuffer* FrameBuffer::Create(int width, int height) {
        switch (GetRenderBackendType()) {
            case RenderBackendType::OpenGL:
                return new OGLFrameBuffer(width, height);
            default:
                return nullptr;
        }
        return nullptr;
    }



    FrameBuffer::FrameBuffer(int width, int height) : m_Width(width), m_Height(height) {
        m_colorAttachment = Texture2D::Create(nullptr, width, height, 4);
    }

    void FrameBuffer::Resize(int width, int height) {
        if (width <= 0 || height <= 0) {
            return;
        }
        if (width == m_Width && height == m_Height) {
            return;
        }
        m_Width = width;
        m_Height = height;
        // 对同一纹理对象重新分配存储，保持纹理 id 不变（ImGui draw list 持有这个 id）
        m_colorAttachment->Resize(width, height);
    }
}
