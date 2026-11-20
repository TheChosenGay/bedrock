#include <bedrock/application.h>
#include "../src/imgui/imgui_layer.h"
#include "../src/debug_layer.h"
#include <glad/glad.h>
#include "log.h"
#include "event.h"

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
        void main()
        {
            gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
        }
        )";
        
        std::string fragmentShader = R"(
        #version 330 core
        layout(location = 0) out vec4 color;
        void main()
        {
            color = vec4(0.8, 0.2, 0.2, 1.0);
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
            m_window->Clear();

            glBindVertexArray(m_vao);
            m_shader->Bind();
            glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, 0);

            m_layerStack.OnUpdate();
            
            

            m_window->SwapBuffers();
        }
    }
    
    void Application::InitRender() {
        float vertices[] = {
            -0.5f, -0.5f, 0.0f,
            0.5f, -0.5f, 0.0f,
            0.0f, 0.5f, 0.0f
        };
        
        uint32_t indices[] = {
            0, 1, 2
        };
        uint32_t verticesBuffer, indexBuffer, vao;
        glGenBuffers(1, &verticesBuffer);
        glGenBuffers(1, &indexBuffer);
        
        glGenVertexArrays(1, &m_vao);
        glBindVertexArray(vao);

        glBindBuffer(GL_ARRAY_BUFFER, verticesBuffer);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    }

    
}