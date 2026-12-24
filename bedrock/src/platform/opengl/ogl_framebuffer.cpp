#include "ogl_framebuffer.h"
#include <glad/glad.h>
#include "log.h"


namespace brk {
    OGLFrameBuffer::OGLFrameBuffer(int width, int height) : FrameBuffer(width, height)  {
        glGenFramebuffers(1, &m_renderId);
        glBindFramebuffer(GL_FRAMEBUFFER, m_renderId);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                m_colorAttachment->GetRenderId(), 0);

        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE) {
            BRK_CORE_ERROR("Framebuffer is not complete: {}", status);
        }
        BRK_ASSERT(status == GL_FRAMEBUFFER_COMPLETE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void OGLFrameBuffer::Bind() {
        glGetIntegerv(GL_VIEWPORT, m_savedViewport);
        glBindFramebuffer(GL_FRAMEBUFFER, m_renderId);
        glViewport(0, 0, m_Width, m_Height);
    }

    void OGLFrameBuffer::Unbind() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
    }
}
