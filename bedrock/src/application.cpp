#include <bedrock/application.h>
#include <iostream>


namespace brk { 
    Application::Application() {
    }

    Application::~Application() {
        
    }

    void Application::Run() {
        std::cout << "Running application: " << name << std::endl;
        while (true);
    }
}