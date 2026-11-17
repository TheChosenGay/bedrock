#pragma once
#include <bedrock/core.h>
#include <string>
#include "../src/window.h"
#include "event.h"

namespace brk {
    class BR_API Application {
    protected:
        std::string name;
        Window * m_window;

        friend Application *CreateApplication();
    public:
        Application();
        void Run();
        virtual ~Application();
    };
}