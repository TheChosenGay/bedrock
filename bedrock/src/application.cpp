#include <bedrock/application.h>
#include "log.h"
#include "event.h"

namespace brk { 
    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
        BRK_REGISTER_OBSERVER(MouseButtonEvent, [this](const MouseButtonEvent& event) {
            BRK_CORE_INFO(fmt::format("Observer: Mouse button: {}, isPressed: {}", event.GetButton(), event.IsPressed()));
        });

        BRK_REGISTER_OBSERVER(MouseScrollEvent, [this](const MouseScrollEvent& event) {
            BRK_CORE_INFO(fmt::format("Observer: Mouse scroll: {}, {}", event.GetScrollX(), event.GetScrollY()));
        });

        BRK_REGISTER_OBSERVER(KeyboardEvent, [this](const KeyboardEvent& event) {
            BRK_CORE_INFO(fmt::format("Observer: Keyboard key: {}", event.GetKeyCode()));
        });
        
        BRK_REGISTER_OBSERVER(WindowResizeEvent, [this](const WindowResizeEvent& event) {
            BRK_CORE_INFO(fmt::format("Observer: Window resize: {}, {}", event.GetWidth(), event.GetHeight()));
        });
    }

    Application::~Application() {
        delete m_window;
    }

    void Application::Run() {
        BRK_CORE_ERROR(name);
        while (!m_window->IsClosed()) {
            m_window->OnUpdate();
        }
    }
    
}