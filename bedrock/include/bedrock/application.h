#pragma once
#include <bedrock/core.h>
#include <memory>
#include <string>
#include "../src/window.h"
#include "../src/layer_stack.h"
#include "event.h"
#include "../src/render/rhi/shader.h"
#include "../src/render/rhi/buffer.h"
#include "../src/render/rhi/vertex_array.h"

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
        
        // 测试opengl render
        void InitRender();
        
    private:
        std::shared_ptr<Shader> m_shader;
        std::shared_ptr<VertexArray> m_vertexArray;
    };
}