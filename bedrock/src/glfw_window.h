#pragma once 
#include "window.h"
#include <GLFW/glfw3.h>

namespace brk {
    class GLFWWindow: public Window {
        private:
        GLFWwindow* window;
        
        void init(const WindowProps& props);
        public:
        GLFWWindow(const WindowProps& props);
        virtual ~GLFWWindow();

        virtual int GetWidth() const override;
        virtual int GetHeight() const override;
        virtual void SetVSync(bool enabled) override;
        virtual bool IsVSync() const override;
        virtual void OnUpdate() override;
        virtual void Close() override;
        virtual bool IsClosed() const override;
        
        private:
        void setupEventCallbacks();
    };
}