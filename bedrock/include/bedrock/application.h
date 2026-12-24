#pragma once
#include <bedrock/core.h>
#include <memory>
#include <string>
#include "../src/window.h"
#include "../src/layer_stack.h"
#include "../src/asset/filewatcher.h"

namespace brk {
    class ImGuiLayer;

    class BR_API Application {
    protected:
        std::string name;
        Window * m_window;
        std::shared_ptr<void> m_nativeWindow;
        std::unique_ptr<FileWatcher> m_fileWatcher;
        LayerStack m_layerStack;
        ImGuiLayer *m_imguiLayer;
    
        friend Application *CreateApplication();
    private:
        void HandleFileChanges();
    public:
        Application();
        void Run();
        virtual ~Application();
        
        // 测试opengl render
        void InitRender();
        
    };
}
