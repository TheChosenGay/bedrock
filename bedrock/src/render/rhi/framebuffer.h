#pragma once
#include "texture.h"


namespace brk {
    class FrameBuffer {
    public:
        FrameBuffer(int width, int height);
        virtual void Bind() = 0;
        virtual void Unbind() = 0;
        virtual void Resize(int width, int height);
        virtual ~FrameBuffer() = default;
        static FrameBuffer* Create(int width, int height);
        unsigned int GetColorAttachmentId() const {return  m_colorAttachment->GetRenderId(); }
        int GetWidth() const { return m_Width; }
        int GetHeight() const { return m_Height; }
    protected:
        Ref<Texture2D> m_colorAttachment;
        int m_Width, m_Height;
    };
}
