#pragma once
#include <bedrock/core.h>
#include <memory>
#include <string>
#include "../src/window.h"
#include "../src/layer_stack.h"
#include "event.h"

namespace brk {
    class ImGuiLayer;

    class BR_API Application {
    protected:
        std::string name;
        Window * m_window;
        std::shared_ptr<void> m_nativeWindow;
        LayerStack m_layerStack;
        friend Application *CreateApplication();
    public:
        Application();
        void Run();
        virtual ~Application();
    };
}