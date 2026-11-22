#include "render_api.h"
#include "api.h"
#include "platform/opengl/ogl_render_api.h"
namespace brk {

    RenderAPI* RenderAPI::Create() {
        switch (GetRenderBackendType()) {
        case RenderBackendType::OpenGL:
            return new OpenGLRenderAPI();
        default:
            BRK_ASSERT(false, "Unsupported render backend type");
            return nullptr;
        }
    }
}