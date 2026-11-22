#include <bedrock/application.h>
#include "../src/imgui/imgui_layer.h"
#include "../src/debug_layer.h"
#include <glad/glad.h>
#include "log.h"
#include "event.h"
#include "render/rhi/render.h"
#include "render/rhi/vertex_layout.h"
#include "render/rhi/vertex_array.h"

namespace brk { 
    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
        m_nativeWindow = std::shared_ptr<void>(m_window->GetNativeHandle(), [](void*) {});

        m_layerStack.PushLayer(new DebugLayer());
        m_layerStack.PushLayer(new ImGuiLayer("ImGui", m_nativeWindow));

        BRK_REGISTER_OBSERVER(MouseButtonEvent, [this](const MouseButtonEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseButtonEvent&>(event));
        });
        
        BRK_REGISTER_OBSERVER(MouseMovedEvent, [this](const MouseMovedEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseMovedEvent&>(event));
        });

        BRK_REGISTER_OBSERVER(MouseScrollEvent, [this](const MouseScrollEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseScrollEvent&>(event));
        });

        BRK_REGISTER_OBSERVER(KeyboardEvent, [this](const KeyboardEvent& event) {
            m_layerStack.OnEvent(const_cast<KeyboardEvent&>(event));
        });
        
        BRK_REGISTER_OBSERVER(WindowResizeEvent, [this](const WindowResizeEvent& event) {
            m_layerStack.OnEvent(const_cast<WindowResizeEvent&>(event));
        });
        
        InitRender();
        std::string vertexShader = R"(
        #version 330 core
        layout(location = 0) in vec3 aPos;
        layout(location = 1) in vec4 aColor;
        out vec4 vColor;
        void main()
        {
            gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
            vColor = aColor;
        }
        )";
        
        std::string fragmentShader = R"(
        #version 330 core
        layout(location = 0) out vec4 color;
        in vec4 vColor;
        void main()
        {
            color = vColor;
        }
        )";
        m_shader.reset(Shader::Create(vertexShader, fragmentShader));
    }

    Application::~Application() {
        m_layerStack.Clear();
        m_nativeWindow.reset();
        delete m_window;
    }

    void Application::Run() {
        BRK_CORE_ERROR(name);
        while (!m_window->IsClosed()) {
            m_window->PollEvents();

            RenderCommand::Clear();
            RenderCommand::ClearColor(glm::vec4(0.2f, 0.3f, 0.3f, 1.0f));
            // render pipeline
            Render::BeginScene();
            Render::Submit(*m_vertexArray, *m_shader);
            Render::EndScene();

            m_layerStack.OnUpdate();
            m_window->SwapBuffers();
        }
    }
    
    void Application::InitRender() {
        float vertices[] = {
            -0.5f, -0.5f, 0.0f, 0.8f, 0.2f, 0.2f, 1.0f,
            0.5f, -0.5f, 0.0f, 0.2f, 0.8f, 0.2f, 1.0f,
            0.0f, 0.5f, 0.0f, 0.2f, 0.2f, 0.8f, 1.0f,
        };
        
        uint32_t indices[] = {
            0, 1, 2
        };

        VertexLayout* layout = VertexLayout::Create({
            {"aPos", ShaderDataType::Float3},
            {"aColor", ShaderDataType::Float4}
        });
        // 绑定顺序: buffer -> layout
        
        VertexBuffer* vertexBuffer = VertexBuffer::Create(vertices, sizeof(vertices));
        vertexBuffer->SetLayout(layout);

        IndexBuffer* indexBuffer = IndexBuffer::Create(indices, sizeof(indices));
        
        m_vertexArray.reset(VertexArray::Create(vertexBuffer, indexBuffer));
    }

    
}