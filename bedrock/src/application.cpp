#include <bedrock/application.h>
#include "log.h"

namespace brk { 
    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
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