#include "imgui_layer.h"
#include "log.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <GLFW/glfw3.h>
#include <stdexcept>

ImGuiKey ImGui_ImplGlfw_KeyToImGuiKey(int keycode, int scancode);

namespace brk {

ImGuiLayer::ImGuiLayer(const std::string& name, std::shared_ptr<void> nativeWindow) : Layer(name) {
    m_NativeWindow = std::weak_ptr<void>(nativeWindow);
}

ImGuiLayer::~ImGuiLayer() {
}

void ImGuiLayer::OnAttach() {
    auto nativeWindow = m_NativeWindow.lock();
    if (!nativeWindow) {
        BRK_CORE_ERROR("ImGui layer requires a native window");
        throw std::runtime_error("ImGui layer requires a native window");
    }

    GLFWwindow* window = static_cast<GLFWwindow*>(nativeWindow.get());
    if (window == nullptr) {
        BRK_CORE_ERROR("ImGui layer requires a native window");
        throw std::runtime_error("ImGui layer requires a native window");
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();
    const float scale = ImGui_ImplGlfw_GetContentScaleForWindow(window);
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale);
    style.WindowRounding = 0.0f;
    style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    style.FontScaleDpi = scale;
    io.ConfigDpiScaleFonts = true;
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true)) {
        ImGui::DestroyContext();
        BRK_CORE_ERROR("Failed to initialize ImGui GLFW backend");
        throw std::runtime_error("Failed to initialize ImGui GLFW backend");
    }
    if (!ImGui_ImplOpenGL3_Init("#version 410")) {
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        BRK_CORE_ERROR("Failed to initialize ImGui OpenGL3 backend");
        throw std::runtime_error("Failed to initialize ImGui OpenGL3 backend");
    }

    BRK_CORE_INFO("ImGui initialized");
}

void ImGuiLayer::OnEvent(Event& event) {
    ImGuiIO& io = ImGui::GetIO();
    
    switch (event.GetEventType()) {
        case EventType::MouseScroll: {
            MouseScrollEvent& mouseScrollEvent = static_cast<MouseScrollEvent&>(event);
            io.MouseWheelH += mouseScrollEvent.GetScrollX();
            io.MouseWheel += mouseScrollEvent.GetScrollY();
            if (io.WantCaptureMouse) {
                event.markHandled();
            }
            break;
        }
        case EventType::MouseButton: {
            if (!io.WantCaptureMouse) {
                break;
            }
            MouseButtonEvent& mouseButtonEvent = static_cast<MouseButtonEvent&>(event);
            io.MouseDown[mouseButtonEvent.GetButton()] = mouseButtonEvent.IsPressed();
            if (io.WantCaptureMouse) {
                event.markHandled();
            }
            break;
        }
        case EventType::MouseMoved: {
            MouseMovedEvent& mouseMovedEvent = static_cast<MouseMovedEvent&>(event);
            io.MousePos = ImVec2(mouseMovedEvent.GetX(), mouseMovedEvent.GetY());
            if (io.WantCaptureMouse) {
                event.markHandled();
            }
            break;
        }
        case EventType::KeyboardEvent: {
            KeyboardEvent& keyboardEvent = static_cast<KeyboardEvent&>(event);
            ImGuiKey key = ImGui_ImplGlfw_KeyToImGuiKey(keyboardEvent.GetKeyCode(), 0);
            if (key != ImGuiKey_None) {
                io.AddKeyEvent(key, keyboardEvent.IsPressed());
            }
            if (io.WantCaptureKeyboard) {
                event.markHandled();
            }
            break;
        }
        case EventType::WindowResize: {
            WindowResizeEvent& windowResizeEvent = static_cast<WindowResizeEvent&>(event);
            io.DisplaySize = ImVec2(windowResizeEvent.GetWidth(), windowResizeEvent.GetHeight());
            event.markHandled();
            break;
        }
        case EventType::WindowClose:
            io.WantCaptureMouse = true;
            io.WantCaptureKeyboard = true;
            event.markHandled();
            break;
        case EventType::None:
        default:
            break;
    }
}

void ImGuiLayer::OnDetach() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiLayer::Begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
}

void ImGuiLayer::End() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    ImGuiIO& io = ImGui::GetIO();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        GLFWwindow* backupContext = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(backupContext);
    }
}

void ImGuiLayer::OnImGuiRender() {
    ImGui::ShowDemoWindow();
}

void ImGuiLayer::OnUpdate() {
}

}
