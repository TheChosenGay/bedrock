#pragma once
#include "render/rhi/context.h"
#include <memory>


namespace brk {
    struct WindowProps {
        const char* title;
        int width;
        int height;
        bool vsync;
        bool isClosed;

        static WindowProps DefaultWindowProps(int width, int height, const char* title, bool vsync = false, bool isClosed = false) {
            return {title, width, height, vsync, isClosed};
        }
    };
    
    
    class Window {
        protected:
        WindowProps props;
        std::unique_ptr<RenderContext> m_context;

        public:
        Window(const WindowProps& props, RenderContext* context) {
            this->props = props;
            m_context.reset(context);
        }
        virtual ~Window() {
        }
        
        virtual int GetWidth() const = 0; 
        virtual int GetHeight() const = 0;
        virtual void SetVSync(bool enabled) = 0;
        virtual bool IsVSync() const = 0;
        virtual void PollEvents() = 0;
        virtual void Clear() = 0;
        virtual void SwapBuffers() = 0;
        virtual void* GetNativeHandle() const = 0;
        virtual void Close() = 0;
        virtual bool IsClosed() const = 0;
        virtual RenderContext* GetRenderContext() const = 0;
    };
    

    Window* CreateWindow(const WindowProps& props);
}