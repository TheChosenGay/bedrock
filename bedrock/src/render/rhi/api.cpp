#include "api.h"

namespace brk {
    static RenderBackendType s_renderType = RenderBackendType::OpenGL;

    RenderBackendType GetRenderBackendType() {
        return s_renderType;
    }

} 