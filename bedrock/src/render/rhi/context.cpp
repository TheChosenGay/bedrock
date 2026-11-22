#include "context.h"
#include <platform/opengl/ogl_context.h>
#include "shader.h"
#include <bedrock/core.h>

namespace brk {
    
    RenderContext* RenderContext::Create() {
        switch (Shader::GetRenderBackendType()) {
        case RenderBackendType::OpenGL:
            return new OpenGLRenderContext();
        default:
            BRK_ASSERT(false, "Unsupported render backend type");
            return nullptr;
        }
    }
} 