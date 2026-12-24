#pragma once
#include "render/rhi/texture.h"

namespace brk {
    class OpenGLTexture2D: public Texture2D {
    public:
        OpenGLTexture2D(const std::string& filepath);
        OpenGLTexture2D(const unsigned char *data, int width, int height, int channels);
        virtual ~OpenGLTexture2D() = default;

        virtual void Bind(int slot) override;
        virtual void Unbind() override;
        virtual unsigned int GetRenderId() const override { return m_renderId; }
        virtual void Resize(int width, int height) override;

    private:
        unsigned int m_renderId;
    };
}
