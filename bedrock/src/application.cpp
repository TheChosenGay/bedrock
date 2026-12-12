#include <bedrock/application.h>
#include "../src/imgui/imgui_layer.h"
#include "../src/debug_layer.h"
#include <glad/glad.h>
#include "log.h"
#include "event.h"
#include "render/rhi/command.h"
#include <glm/gtc/matrix_transform.hpp>

namespace brk { 
    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
        m_nativeWindow = std::shared_ptr<void>(m_window->GetNativeHandle(), [](void*) {});

        m_layerStack.PushOverLayer(new ImGuiLayer("ImGui", m_nativeWindow));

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

            RenderCommand::ClearColor(glm::vec4(0.2f, 0.3f, 0.3f, 1.0f));
            RenderCommand::Clear();

            m_layerStack.OnUpdate();

            m_window->SwapBuffers();
        }
    }
    
    void Application::InitRender() {

    }

    
}
