#pragma once

#include "bedrock/application.h"

#define BRK_CREATE_APPLICATION(app_name) \
    brk::Application* brk::CreateApplication() { \
        Application* app =  new app_name(); \
        app->name = #app_name; \
        return app; \
    }

namespace brk {
    Application* CreateApplication();
}

extern brk::Application* brk::CreateApplication();

int main(int argc, char** argv) {
    brk::Application* app = brk::CreateApplication();
    app->Run();
    delete app;
}
