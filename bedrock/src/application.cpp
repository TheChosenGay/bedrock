#include <bedrock/application.h>
#include "../src/imgui/imgui_layer.h"
#include <glad/glad.h>
#include "asset/manager.h"
#include "log.h"
#include "event.h"
#include "render/rhi/command.h"
#include <glm/gtc/matrix_transform.hpp>
#include "asset/filewatcher.h"
#include "file/filesystem.h"

namespace brk {

    namespace {
        // 新建 meta 时的初始 version
        constexpr uint64_t kInitialMetaVersion = 1;
    }

    Application::Application() {
        m_window = CreateWindow(WindowProps::DefaultWindowProps(1280, 720, "Bedrock"));
        m_nativeWindow = std::shared_ptr<void>(m_window->GetNativeHandle(), [](void*) {});

        m_imguiLayer = new ImGuiLayer("ImGui", m_nativeWindow);
        m_layerStack.PushOverLayer(m_imguiLayer);

        BRK_REGISTER_OBSERVER(MouseButtonEvent, [this](const MouseButtonEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseButtonEvent&>(event));
        });
        
        BRK_REGISTER_OBSERVER(MouseMovedEvent, [this](const MouseMovedEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseMovedEvent&>(event));
        });

        BRK_REGISTER_OBSERVER(MouseScrollEvent, [this](const MouseScrollEvent& event) {
            m_layerStack.OnEvent(const_cast<MouseScrollEvent&>(event));
        });

        BRK_REGISTER_OBSERVER(KeyboardEvent, [this](const KeyboardEvent& event) {
            m_layerStack.OnEvent(const_cast<KeyboardEvent&>(event));
        });
        
        BRK_REGISTER_OBSERVER(WindowResizeEvent, [this](const WindowResizeEvent& event) {
            m_layerStack.OnEvent(const_cast<WindowResizeEvent&>(event));
        });

        AssetManager::GetInstance()->LoadMeta();

        m_fileWatcher.reset(FileWatcher::Create(AssetManager::GetInstance()->GetRootPath()));
        // 启动file watcher 线程
        m_fileWatcher->Start();
        
        InitRender();
    }

    Application::~Application() {
        m_layerStack.Clear();
        m_nativeWindow.reset();
        delete m_window;
    }

    void Application::Run() {
        BRK_CORE_ERROR(name);
        while (!m_window->IsClosed()) {
            
            HandleFileChanges();

            m_window->PollEvents();

            RenderCommand::ClearColor(glm::vec4(0.2f, 0.3f, 0.3f, 1.0f));
            RenderCommand::Clear();

            m_layerStack.OnUpdate();

            m_imguiLayer->Begin();
            m_layerStack.OnImGuiRender();
            m_imguiLayer->End();

            m_window->SwapBuffers();
        }
    }
    
    void Application::InitRender() {

    }

    void Application::HandleFileChanges() {
        std::vector<FileChangeInfo> file_changes = m_fileWatcher->DrainChanges();
        for (const FileChangeInfo& change : file_changes) {
            if (change.type != FileChangeType::Add) {
                continue;
            }
            // meta 和原子写产生的临时文件本身不生成 meta，否则会自触发循环
            if (FileSystem::IsMetaFile(change.path) || FileSystem::IsTempFile(change.path)) {
                continue;
            }
            if (!FileSystem::IsRegularFile(change.path)) {
                continue;
            }
            // 已有 meta（例如移动过来的文件）不覆盖，UUID 保持不变
            if (FileSystem::Exists(FileSystem::GetMetaPath(change.path))) {
                continue;
            }

            // 监听事件给的是绝对路径（物理路径），存进 meta 的统一是相对资产根的虚拟路径。
            const std::string virtualPath = AssetManager::GetInstance()->ToVirtualPath(change.path);
            if (virtualPath.empty()) {
                continue;
            }

            const AssetType type = GetAssetTypeFromPath(change.path);
            const UUid id = UUid::Generate();
            const AssetMeta meta(id, kInitialMetaVersion, type, virtualPath);
            if (FileSystem::WriteMeta(change.path, meta)) {
                BRK_CORE_INFO("Created meta for {} (uuid={:016x}{:016x}, version={}, type={})",
                              change.path, id.high, id.low, kInitialMetaVersion, AssetTypeToString(type));
            }
        }
    }

    
}
