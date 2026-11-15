#pragma once
#include <bedrock/core.h>
#include <string>

namespace brk {
    class BR_API Application {
    protected:
        std::string name;
        friend Application *CreateApplication();
    public:
        Application();
        void Run();
        virtual ~Application();
    };
}