#pragma once 
#include "window.h"
#include <GLFW/glfw3.h>

namespace brk {
    class GLFWWindow: public Window {
        private:
        GLFWwindow* window;
        void init(const WindowProps& props);
        public:
        GLFWWindow(const WindowProps& props, RenderContext* context);
        virtual ~GLFWWindow();

        virtual int GetWidth() const override;
        virtual int GetHeight() const override;
        virtual void SetVSync(bool enabled) override;
        virtual bool IsVSync() const override;
        virtual void PollEvents() override;
        virtual void Clear() override;
        virtual void SwapBuffers() override;
        virtual void* GetNativeHandle() const override;
        virtual void Close() override;
        virtual bool IsClosed() const override;
        virtual RenderContext* GetRenderContext() const override;
        
        private:
        void setupEventCallbacks();
    };
}