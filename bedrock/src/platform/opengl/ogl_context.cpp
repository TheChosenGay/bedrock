#include "ogl_context.h"
#include "window.h"
#include <glad/glad.h>
#include "log.h"
#include <bedrock/core.h>

namespace brk {
    OpenGLRenderContext::OpenGLRenderContext(): m_windowHandle(nullptr) {
    }

    void OpenGLRenderContext::Init(const Window& window) {
        m_windowHandle = static_cast<GLFWwindow*>(window.GetNativeHandle());
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
            BRK_CORE_ERROR("Failed to initialize GLAD");
            BRK_ASSERT(false, "Failed to initialize GLAD");
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void OpenGLRenderContext::SwapBuffers() {
        glfwSwapBuffers(m_windowHandle);
    }

}
