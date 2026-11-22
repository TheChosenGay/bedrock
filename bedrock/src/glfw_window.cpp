#include "window.h"
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include "log.h"
#include "event.h"
#include "glfw_window.h"


namespace brk {
    
    Window* CreateWindow(const WindowProps& props) {
        RenderContext* context = RenderContext::Create();
        return new GLFWWindow(props, context);
    }
    
    GLFWWindow::GLFWWindow(const WindowProps& props, RenderContext* context) : Window(props, context) {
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

    RenderContext* GLFWWindow::GetRenderContext() const {
        return m_context.get();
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
    
    void GLFWWindow::PollEvents() {
        glfwPollEvents();
    }

    void GLFWWindow::Clear() {
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    void GLFWWindow::SwapBuffers() {
        m_context->SwapBuffers();
    }

    void* GLFWWindow::GetNativeHandle() const {
        return window;
    }
    
    void GLFWWindow::init(const WindowProps& props) {
        
        if (!glfwInit()) {
            BRK_CORE_ERROR("Failed to initialize GLFW");
            throw std::runtime_error("Failed to initialize GLFW");
        }
        // 配合 glad 使用，设置为OpenGL 4.1 Core Profile
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        
        window = glfwCreateWindow(props.width, props.height, props.title, nullptr, nullptr);
        if (!window) {
            BRK_CORE_ERROR("Failed to create GLFW window");
            throw std::runtime_error("Failed to create GLFW window");
        }
        // 设置当前window为线程上下文，后续OpenGL操作将使用该窗口的上下文
        glfwMakeContextCurrent(window);
        
        m_context->Init(*this);
        setupEventCallbacks();
        
        glfwSwapInterval(props.vsync ? 1 : 0);
    }

    
    void GLFWWindow::setupEventCallbacks() {
        glfwSetKeyCallback(window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
            BRK_DISPATCH(KeyboardEvent(key, action == GLFW_PRESS));
        });
        
        glfwSetCursorPosCallback(window, [](GLFWwindow* window, double xpos, double ypos) {
            BRK_DISPATCH(MouseMovedEvent(xpos, ypos));
        });
        
        glfwSetMouseButtonCallback(window, [](GLFWwindow* window, int button, int action, int mods) {
            double x = 0.0;
            double y = 0.0;
            glfwGetCursorPos(window, &x, &y);
            if (action == GLFW_PRESS) {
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
        
        glfwSetWindowUserPointer(window, (void*)&props);
        glfwSetWindowSizeCallback(window, [](GLFWwindow* window, int width, int height) {
            WindowProps* props = (WindowProps*)glfwGetWindowUserPointer(window);
            props->width = width;
            props->height = height;
            BRK_DISPATCH(WindowResizeEvent(width, height));
            glViewport(0, 0, width, height);
        });
        glfwSetWindowCloseCallback(window, [](GLFWwindow* window) {
            WindowProps* props = (WindowProps*)glfwGetWindowUserPointer(window);
            props->isClosed = true;
            BRK_DISPATCH(WindowCloseEvent());
        });
    }
        
}