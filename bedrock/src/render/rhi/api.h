#pragma once

namespace brk {
    enum class RenderBackendType {
        None = 0,
        OpenGL = 1,
    };
    RenderBackendType GetRenderBackendType();
}
