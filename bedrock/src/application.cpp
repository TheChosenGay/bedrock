#include <bedrock/application.h>
#include "log.h"
#include "event/mouse.h"
#include "event/dispatch.h"

namespace brk { 
    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
        BRK_REGISTER_OBSERVER(EventType::Mouse, [](Event& event) {
            MouseButtonEvent& mouseEvent = static_cast<MouseButtonEvent&>(event);
            BRK_CORE_INFO(fmt::format("Observer: Mouse button: {}, isPressed: {}", mouseEvent.GetButton(), mouseEvent.IsPressed()));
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