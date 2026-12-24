#pragma once
#include "render/rhi/framebuffer.h"


namespace brk {
    class OGLFrameBuffer : public FrameBuffer {
    public:
        OGLFrameBuffer(int width, int height);
        void Bind() override;
        void Unbind() override;
        ~OGLFrameBuffer() override = default;
    protected:
        unsigned int m_renderId = 0;
        int m_savedViewport[4] = {0, 0, 0, 0};
    };
}
