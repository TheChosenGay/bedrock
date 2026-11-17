#include "window.h"
#include <GLFW/glfw3.h>
#include "log.h"
#include "event.h"
#include "glfw_window.h"


namespace brk {
    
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
    
    bool GLFWWindow::IsClosed() const {
        return glfwWindowShouldClose(window);
    }
    
    void GLFWWindow::OnUpdate() {
        glfwPollEvents();
        glfwSwapBuffers(window);
    }
    
    void GLFWWindow::init(const WindowProps& props) {
        
        if (!glfwInit()) {
            BRK_CORE_ERROR("Failed to initialize GLFW");
            throw std::runtime_error("Failed to initialize GLFW");
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        
        window = glfwCreateWindow(props.width, props.height, props.title, nullptr, nullptr);
        if (!window) {
            BRK_CORE_ERROR("Failed to create GLFW window");
            throw std::runtime_error("Failed to create GLFW window");
        }
        // 设置当前window为线程上下文，后续OpenGL操作将使用该窗口的上下文
        glfwMakeContextCurrent(window);
        
        setupEventCallbacks();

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

    
    void GLFWWindow::setupEventCallbacks() {
        glfwSetKeyCallback(window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
            BRK_DISPATCH(KeyboardEvent(key));
        });
        

        glfwSetMouseButtonCallback(window, [](GLFWwindow* window, int button, int action, int mods) {
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            if (action == GLFW_PRESS) {
                BRK_CORE_INFO(fmt::format("Mouse button pressed: {}", button));
                BRK_DISPATCH(MouseButtonEvent(x, y, button, true));
            } else if (action == GLFW_RELEASE) {
                BRK_DISPATCH(MouseButtonEvent(x, y, button, false)); }
        });
        
        glfwSetScrollCallback(window, [](GLFWwindow* window, double xoffset, double yoffset) {
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            BRK_DISPATCH(MouseScrollEvent(x, y, xoffset, yoffset));
        });
        
    }
        
}