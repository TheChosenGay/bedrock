#pragma once

namespace brk {
    class Window;

    class RenderContext{
    public:
        virtual void Init(const Window& window) = 0;
        virtual void SwapBuffers() = 0;

        static RenderContext* Create();
        virtual ~RenderContext() = default;
    };
}
