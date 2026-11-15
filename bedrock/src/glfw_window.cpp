#include "window.h"
#include <GLFW/glfw3.h>
#include <iostream>


namespace brk {
    class GLFWWindow: public Window {
        private:
        GLFWwindow* window;
        
        void init(const WindowProps& props);
        public:
        GLFWWindow(const WindowProps& props);
        virtual ~GLFWWindow();

        virtual int GetWidth() const override;
        virtual int GetHeight() const override;
        virtual void SetVSync(bool enabled) override;
        virtual bool IsVSync() const override;
        virtual void OnUpdate() override;
        virtual void Close() override;
    };
    
    Window* CreateWindow(const WindowProps& props) {
        return new GLFWWindow(props);
    }
    
    GLFWWindow::GLFWWindow(const WindowProps& props) : Window(props) {
        init(props);
    }

    GLFWWindow::~GLFWWindow() {
        glfwDestroyWindow(window);
        glfwTerminate();
    }

    int GLFWWindow::GetWidth() const {
        return props.width;
    }
    
    int GLFWWindow::GetHeight() const {
        return props.height;
    }

    void GLFWWindow::SetVSync(bool enabled) {
        props.vsync = enabled;
    }

    bool GLFWWindow::IsVSync() const {
        return props.vsync;
    }
    
    void GLFWWindow::Close() {
        glfwSetWindowShouldClose(window, true);
    }
    
    void GLFWWindow::OnUpdate() {
        glfwPollEvents();
        glfwSwapBuffers(window);
    }
    
    void GLFWWindow::init(const WindowProps& props) {
        
        if (!glfwInit()) {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            throw std::runtime_error("Failed to initialize GLFW");
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        
        window = glfwCreateWindow(props.width, props.height, props.title, nullptr, nullptr);
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            throw std::runtime_error("Failed to create GLFW window");
        }
        
        glfwMakeContextCurrent(window);
        glfwSetWindowUserPointer(window, (void*)&props);
        glfwSetWindowSizeCallback(window, [](GLFWwindow* window, int width, int height) {
            WindowProps* props = (WindowProps*)glfwGetWindowUserPointer(window);
            props->width = width;
            props->height = height;
        });
        glfwSetWindowCloseCallback(window, [](GLFWwindow* window) {
            WindowProps* props = (WindowProps*)glfwGetWindowUserPointer(window);
            props->isClosed = true;
        });
        
        glfwSwapInterval(props.vsync ? 1 : 0);
    }
        
}