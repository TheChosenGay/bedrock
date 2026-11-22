#pragma once
#include <render/rhi/context.h>
#include <GLFW/glfw3.h>

namespace brk {
    class OpenGLRenderContext : public RenderContext {
    public:
        OpenGLRenderContext();
        virtual void Init(const Window& window) override;
        virtual void SwapBuffers() override;
    private:
        GLFWwindow* m_windowHandle;
    };
}