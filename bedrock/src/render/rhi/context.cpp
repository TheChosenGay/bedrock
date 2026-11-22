#include "context.h"
#include <platform/opengl/ogl_context.h>
#include <bedrock/core.h>
#include <render/rhi/render_api.h>
#include "api.h"

namespace brk {
    
    RenderContext* RenderContext::Create() {
        switch (GetRenderBackendType()) {
        case RenderBackendType::OpenGL:
            return new OpenGLRenderContext();
        default:
            BRK_ASSERT(false, "Unsupported render backend type");
            return nullptr;
        }
    }
} 