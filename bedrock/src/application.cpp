#include <bedrock/application.h>
#include "log.h"


namespace brk { 
    Application::Application() {
    }

    Application::~Application() {
        
    }

    void Application::Run() {
        BRK_CORE_ERROR(name);
        while (true);
    }
}