# Hazel 架构参考与游戏引擎子系统协作蓝图

> **文档用途**：Bedrock 的架构学习与设计参照。回答"游戏引擎各子系统如何沟通、如何抽象、Renderer 为什么这么设计、Hazel 是否多线程"这四个问题。
>
> **事实基准**：TheCherno/Hazel 公开仓库（`https://github.com/TheCherno/Hazel`），最后提交 2023-10-27。公开版是教学快照；TheCherno 的私有 `Hazel-dev` 有更多实现（渲染器重写、资产系统等），本文只对公开版代码负责。
>
> **标注约定**：
> - **【Hazel 已实现】**：公开仓库里有真实代码，可直接对照阅读。
> - **【通用蓝图】**：Hazel 公开版没有，按主流引擎（Unity/Unreal/Godot/自研引擎）的通行做法给出，供 Bedrock 的 3D 阶段使用。
>
> **文档版本**：0.1（2026-12-10）
>
> **许可提醒**：Hazel 使用 Apache 2.0。参考架构没问题；如果直接复制代码，需要保留版权与许可声明。

---

## 目录

1. [先回答你的问题（TL;DR）](#1-先回答你的问题tldr)
2. [Hazel 的能力边界](#2-hazel-的能力边界)
3. [全局架构与依赖规则](#3-全局架构与依赖规则)
4. [启动流程、对象所有权、帧循环](#4-启动流程对象所有权帧循环)
5. [核心抽象逐层拆解](#5-核心抽象逐层拆解)
6. [渲染系统：设计、实现、为什么](#6-渲染系统设计实现为什么)
7. [ECS / Scene](#7-ecs--scene)
8. [子系统协作蓝图（核心章节）](#8-子系统协作蓝图核心章节)
9. [多线程：Hazel 的现状与通用蓝图](#9-多线程hazel-的现状与通用蓝图)
10. [工程结构与依赖管理](#10-工程结构与依赖管理)
11. [Bedrock 迁移路线](#11-bedrock-迁移路线)
12. [Hazel 源码阅读清单](#12-hazel-源码阅读清单)
13. [附录：术语与关键文件索引](#13-附录术语与关键文件索引)

---

## 1. 先回答你的问题（TL;DR）

### 1.1 你的问题是什么

你要解决的不是"Hazel 某个类怎么写"，而是：

> **一个游戏引擎里，画面、动画、物理、碰撞检测、AI、ECS、脚本、序列化这些子系统，如何在不互相绑死的前提下协作？它们各自拥有什么状态、按什么顺序执行、通过什么方式交换数据？Renderer 应该怎么分层，为什么这么分层？多线程应该加在哪里？**

这是"蓝图级"问题。答案可以压缩成一句话：

> **ECS 的组件数据是集成总线，系统是读写组件的函数，帧循环是调度器，事件是低频通知，接口是外部能力，渲染器只是最终消费者。**

### 1.2 三个直接答案

**Q1：各子系统怎么沟通？**

| 通信方式 | 适用场景 | 例子 |
|---|---|---|
| **组件数据（共享内存）** | 同帧、高频、批量、需要确定顺序 | 物理写 Transform；渲染读 Transform + Sprite；动画写骨骼/帧 |
| **事件 / 消息** | 低频、反应式、解耦 | 碰撞进入/离开、触发器、UI 点击、游戏事件 |
| **服务接口** | 需要替换实现的外部能力 | `IPhysicsWorld::Raycast`、`IAudio::Play`、`IAssetManager::Load` |
| **脚本/反射桥** | 跨语言、编辑器、网络 | Entity API、组件序列化、Inspector 绘制 |

系统之间**不要**直接互相调用（AI 不调 Renderer，Physics 不调 UI）。谁写数据、谁读数据，通过组件契约和固定帧序约定。

**Q2：Renderer 为什么这么设计？**

四层：**渲染前端（Renderer2D/3D）→ 静态门面（RenderCommand）→ 后端接口（RendererAPI）→ 平台实现（OpenGL/Vulkan/Metal）**。资源用"抽象基类 + 工厂 + `Ref`"。

目的：
- 游戏/场景代码不碰图形 API，后端可替换；
- 2D 批处理把成千上万次 draw call 压到个位数；
- 编辑器可以把场景渲染到 Framebuffer，再作为纹理嵌进 ImGui；
- 资源生命周期统一，编辑器/运行时共用同一套渲染代码。

**Q3：Hazel 是否实现了多线程？**

**公开版没有真正实现引擎多线程。**

- 主循环、ECS、物理（Box2D）、脚本（Mono）、渲染全部在**主线程**。
- 唯一的线程相关设施是 `Application::SubmitToMainThread` + 互斥锁的任务队列，被脚本文件监听（filewatch 库的线程）用来把"程序集变了，需要重载"的请求投递回主线程。
- 有一个可选的性能插桩器（`Instrumentor`，类似 Tracy 的 Chrome Tracing 输出），默认关闭（`HZ_PROFILE 0`）。
- **没有**：Job System、渲染线程、异步资产加载、并行 ECS、物理线程、多线程命令录制。

通用引擎的线程蓝图与 Bedrock 的引入顺序见[第 9 节](#9-多线程hazel-的现状与通用蓝图)。

---

## 2. Hazel 的能力边界

先把"哪些是 Hazel 教的、哪些是我们要补的"分清楚，避免把通用设计误当成 Hazel 的实现。

| 能力 | 公开版 | 说明 |
|---|---|---|
| 2D 批处理渲染（quad/circle/line/text） | ✅ | Renderer2D，OpenGL |
| 3D 渲染 | ❌ | 公开版没有 3D 渲染器；README 说目标是 3D 但 2D 先行 |
| Orthographic / Perspective 相机 | ✅ | SceneCamera + EditorCamera（透视轨道） |
| ECS | ✅ | EnTT + Scene/Entity 薄封装 |
| 场景序列化 | ✅ | YAML（yaml-cpp），UUID，组件逐项读写 |
| 编辑器（Hierarchy/Inspector/Viewport/Content Browser/Gizmo） | ✅ | Hazelnut |
| 2D 物理 / 碰撞 | ✅ | Box2D：Rigidbody2D + Box/CircleCollider2D |
| 碰撞查询（raycast/overlap） | 部分 | Box2D 能力在，但没有统一的高层查询接口 |
| C# 脚本 | ✅ | Mono；ScriptEngine + ScriptGlue |
| 动画 | ❌ | 无 Animator、无骨骼、无精灵帧动画系统 |
| AI / 寻路 / 行为树 | ❌ | 无 |
| 音频 | ❌ | 无 |
| 网络 | ❌ | 无 |
| 资产管理系统 | ❌ | 纹理按路径直接加载；`Project` 只提供目录 |
| 多线程 | ❌ | 见 Q3 |
| 性能分析 | 部分 | 自带 Instrumentor，默认关闭 |
| 平台 | Windows | 公开版窗口/文件对话框是 Win32；OpenGL 后端用 4.5 DSA，macOS 4.1 不可直接用 |

> 结论：Hazel 公开版能教你 **2D 引擎的完整闭环 + 渲染器分层 + ECS 集成第三方库的范式**；动画、AI、音频、网络、3D、资产、多线程要按本文的通用蓝图自己长。

---

## 3. 全局架构与依赖规则

### 3.1 分层图

```mermaid
flowchart TB
  subgraph Client["客户端层"]
    Sandbox["Sandbox（游戏 / 示例）"]
    Hazelnut["Hazelnut（编辑器）"]
  end

  subgraph App["应用层"]
    Application["Application<br/>主循环 / 主线程队列"]
    LayerStack["LayerStack<br/>Layer / Overlay"]
    Window["Window<br/>GLFW / 事件源"]
    Input["Input<br/>轮询"]
    Time["Time / Timestep"]
    Events["Event<br/>阻塞式派发"]
  end

  subgraph SceneLayer["场景层"]
    Scene["Scene<br/>EnTT registry / 更新调度"]
    Entity["Entity<br/>轻量句柄"]
    Components["Components<br/>纯数据"]
    Serializer["SceneSerializer<br/>YAML + UUID"]
    Project["Project<br/>资产目录 / 项目配置"]
  end

  subgraph RenderFront["渲染前端层"]
    Renderer["Renderer<br/>场景级 API"]
    Renderer2D["Renderer2D<br/>批处理"]
    Camera["Camera / EditorCamera"]
  end

  subgraph RHI["RHI 抽象层"]
    RenderCommand["RenderCommand<br/>静态门面"]
    RendererAPI["RendererAPI<br/>后端虚接口"]
    Resources["Shader / Texture / Buffer<br/>VAO / Framebuffer / UBO"]
  end

  subgraph Platform["平台后端层"]
    OpenGL["Platform/OpenGL"]
    WinPlatform["Platform/Windows<br/>GLFW + Win32"]
  end

  Sandbox --> App
  Hazelnut --> App
  Hazelnut --> RenderFront
  Hazelnut --> SceneLayer
  App --> SceneLayer
  App --> RenderFront
  SceneLayer --> RenderFront
  RenderFront --> RenderCommand
  RenderCommand --> RendererAPI
  RendererAPI --> OpenGL
  Resources --> OpenGL
  Window --> WinPlatform
  Input --> WinPlatform
  Serializer -.-> Components
  Project -.-> Serializer
```

### 3.2 依赖规则（必须守住）

1. **只有 `Platform/*` 知道图形 API、窗口系统、操作系统。**
2. 上层永远不 `#include <glad/glad.h>`（Bedrock 对应 `glad/glad.h`）。
3. 引擎核心不依赖编辑器；编辑器只是"另一个 Application + 一个 EditorLayer"。
4. Scene 不直接调 GL；它只调渲染前端。
5. 资源创建统一走 `Create()` 工厂；后端选择由 `RendererAPI::API` 决定。
6. 第三方库类型不进入组件的序列化字段（物理用 `void*` 运行时指针隔离）。

### 3.3 Hazel 目录结构

```
Hazel/
├── Hazel/                      # 引擎（静态库）
│   ├── src/Hazel/
│   │   ├── Core/               # Application, Layer, Window, Input, Log, UUID, Timestep
│   │   ├── Events/             # Event 基类 + 各类事件
│   │   ├── Renderer/           # Renderer, Renderer2D, RendererAPI, 资源抽象, Camera
│   │   ├── Scene/              # Scene, Entity, Components, SceneSerializer, SceneCamera
│   │   ├── Scripting/          # ScriptEngine, ScriptGlue（Mono）
│   │   ├── Physics/            # Physics2D.h（Box2D 集成声明）
│   │   ├── Project/            # Project / ProjectSerializer
│   │   ├── ImGui/              # ImGuiLayer
│   │   ├── Debug/              # Instrumentor
│   │   ├── Math/               # DecomposeTransform 等
│   │   └── Utils/              # 文件对话框等平台工具
│   ├── src/Platform/OpenGL/    # OpenGL 后端实现
│   ├── src/Platform/Windows/   # Windows 窗口/输入/文件对话框
│   └── vendor/                 # EnTT, Box2D, Mono, yaml-cpp, stb, imgui...
├── Hazelnut/                   # 编辑器（Application + EditorLayer + Panels）
├── Sandbox/                    # 游戏/示例（Sandbox2D 等）
└── Hazel-ScriptCore/           # C# 核心程序集
```

### 3.4 模块职责表

| 模块 | 职责 | 非职责 |
|---|---|---|
| `Core` | 应用骨架、窗口、层、输入、时间、UUID、日志 | 场景、渲染细节 |
| `Events` | 事件类型、派发、类别 | 事件总线/网络消息 |
| `Renderer` | 渲染前端、资源抽象、相机 | 游戏规则、资产导入 |
| `Scene` | 实体/组件、更新调度、场景序列化 | 窗口、UI |
| `Scripting` | C# 运行时桥接、字段序列化 | 游戏逻辑本身 |
| `Physics` | Box2D 集成、刚体/碰撞组件同步 | 渲染、AI |
| `Project` | 项目目录与配置 | 资产数据库（公开版没有） |
| `ImGui` | 编辑器 UI 接入、事件阻塞 | 游戏 UI 系统 |
| `Platform` | 窗口/输入/GL 上下文/GL 实现 | 上层任何逻辑 |

---

## 4. 启动流程、对象所有权、帧循环

### 4.1 启动时序

```mermaid
sequenceDiagram
  participant Main as main()
  participant App as Application
  participant Win as Window (GLFW)
  participant GC as GraphicsContext
  participant RC as RenderCommand
  participant API as OpenGLRendererAPI
  participant R2 as Renderer2D
  participant UI as ImGuiLayer

  Main->>App: CreateApplication(args)
  App->>Win: Window::Create(props)
  Win->>GC: GraphicsContext::Create + Init
  App->>Win: SetEventCallback(Application::OnEvent)
  App->>RC: Renderer::Init()
  RC->>API: RendererAPI::Create + Init()
  Note over API: 开 blend / depth / debug callback
  App->>R2: Renderer2D::Init()
  Note over R2: VAO/VBO/IBO、白纹理、shader、Camera UBO
  App->>UI: PushOverlay(ImGuiLayer)
  UI->>UI: OnAttach() → ImGui_ImplGlfw + ImGui_ImplOpenGL3
  App->>App: Run()
```

对应文件：
- `Hazel/src/Hazel/Core/EntryPoint.h`
- `Hazel/src/Hazel/Core/Application.cpp`
- `Hazel/src/Platform/Windows/WindowsWindow.cpp`
- `Hazel/src/Hazel/Renderer/Renderer.cpp`
- `Hazel/src/Hazel/Renderer/Renderer2D.cpp`

### 4.2 所有权约定

| 对象 | 所有权 | 说明 |
|---|---|---|
| `Window` | `Scope<Window>`（unique_ptr） | Application 独占 |
| `Layer` | 裸 `Layer*`，LayerStack 负责 delete | Push 即拥有 |
| Shader/Texture/VAO/Buffer/FBO/UBO | `Ref`（shared_ptr） | 共享资源 |
| `RendererAPI` | `static Scope<RendererAPI>` | 进程级单例 |
| Renderer2D 资源 | `static Renderer2DData s_Data` | 进程级单例 |
| ScriptEngine / Project | 静态数据 | 进程级单例 |
| 物理 body/fixture | 组件里的 `void*`，Scene 创建/销毁 | 序列化数据与运行时对象分离 |

`Ref`/`Scope` 是 Hazel 最重要的所有权约定：
- **需要共享、跨越多个组件/系统** → `Ref`；
- **唯一拥有** → `Scope`；
- 工厂统一 `CreateRef<T>` / `CreateScope<T>`，避免裸 `new` 散落。

> Bedrock 现状：大量裸指针 + 手工 `shared_ptr`，且 `RenderContext` 没有虚析构（`bedrock/src/window.h:23` 用 `unique_ptr<RenderContext>` 持有抽象基类）——这是必须优先修的 UB。

### 4.3 帧循环

`Application::Run()`（`Hazel/src/Hazel/Core/Application.cpp:89`）：

```
while (running):
    time = Time::GetTime()
    ts = time - lastTime
    lastTime = time

    ExecuteMainThreadQueue()       // 线程 → 主线程的任务

    if (!minimized):
        for layer in layers:
            layer->OnUpdate(ts)    // 逻辑 / 场景更新

        ImGuiLayer->Begin()
        for layer in layers:
            layer->OnImGuiRender() // 编辑器 UI / 游戏内 UI
        ImGuiLayer->End()          // ImGui::Render + RenderDrawData

    window->OnUpdate()             // glfwPollEvents + SwapBuffers
```

关键点：
- **Update 在前、ImGui 在后、SwapBuffers 最后。**
- 编辑器把场景渲染到 Framebuffer，ImGui 只是把 Framebuffer 纹理当图片画出来。
- 所有 Layer 共享同一个 `Timestep`；没有固定步长物理循环（Hazel 的 Box2D 直接用帧 dt，这是简化）。

### 4.4 事件流

```
GLFW callback（WindowsWindow.cpp）
  → 构造 Event
  → data.EventCallback(event)          // Application::OnEvent
  → Application::OnEvent
      ├─ EventDispatcher 处理 WindowClose / WindowResize
      └─ 反向遍历 LayerStack：
            ImGuiLayer::OnEvent(e)     // UI 优先，必要时 BlockEvents
            EditorLayer::OnEvent(e)    // 快捷键 / gizmo / 选择
          if (e.Handled) break
```

- **事件管边沿**：按下/抬起、滚动、窗口变化。
- **Input 轮询管持续**：`Input::IsKeyPressed(Key::W)` 直接读 GLFW。
- `ImGuiLayer::BlockEvents(bool)` 控制 UI 是否吞输入；EditorLayer 在视口 hover 时调用 `BlockEvents(!viewportHovered)`。

---

## 5. 核心抽象逐层拆解

### 5.1 Application / Layer / LayerStack

```cpp
class Layer {
public:
    virtual void OnAttach() {}
    virtual void OnDetach() {}
    virtual void OnUpdate(Timestep ts) {}
    virtual void OnImGuiRender() {}
    virtual void OnEvent(Event& event) {}
};
```

- `Application` 拥有 Window、LayerStack、ImGuiLayer；负责初始化、主循环、事件分发、主线程队列。
- `LayerStack`：普通层插在 Overlay 之前；事件**反向**遍历（Overlay 在最后，所以先收到事件）。
- `PushLayer` 用于游戏/编辑器层；`PushOverlay` 用于 ImGui。
- **编辑器只是一个 Layer**。引擎核心不知道 Hazelnut 的存在。

### 5.2 Window / GraphicsContext / Input

- `Window`：纯虚接口 + `Window::Create` 工厂；平台实现负责 GLFW 回调 → Event。
- `GraphicsContext`：渲染上下文抽象（创建/Init/SwapBuffers）；OpenGL 实现负责 GLAD 加载和 `glfwSwapBuffers`。
- `Input`：静态轮询接口，平台实现直接读 GLFW。事件与轮询是两套互补机制。

> Bedrock 对应：`Window` + `RenderContext`。建议把 `RenderContext::Init` 从"接收 `Window&`"改成"接收原生窗口句柄"，避免 RHI 反向依赖 Window。

### 5.3 Event

- `Event` 基类 + 具体事件；`GetStaticType()` + `GetEventType()` + 类别位标志 + `Handled`。
- `EventDispatcher::Dispatch<T>(fn)` 做类型匹配；事件同步、阻塞派发。
- 事件类别（Application/Input/Keyboard/Mouse/MouseButton）用于过滤。

### 5.4 Time / Timestep

- `Time::GetTime()` 秒级时间；`Timestep` 是帧间隔。
- 所有 Update 都带 dt；不写死 60Hz。
- 【通用蓝图】物理应该用固定步长（如 1/60）+ 累加器，渲染用可变步长 + 插值；Hazel 公开版没有做，Bedrock 的物理阶段应该做。

### 5.5 Ref / Scope / 工厂

```cpp
template<typename T> using Ref = std::shared_ptr<T>;
template<typename T> using Scope = std::unique_ptr<T>;
template<typename T, typename... Args> Ref<T> CreateRef(Args&&... args);
template<typename T, typename... Args> Scope<T> CreateScope(Args&&... args);
```

### 5.6 静态子系统与代价

Hazel 用静态单例换开发速度：
- `Application::s_Instance`
- `Renderer2D::s_Data`
- `RenderCommand::s_RendererAPI`
- `ScriptEngine::s_Data`
- `Project::s_ActiveProject`

优点：客户端代码极简。
代价：难测试、难多实例、初始化/销毁顺序隐式。

> Bedrock 建议：第一版沿用静态单例以追求闭环速度；等 3D 多编辑器视口/多场景出现时，再把它们收进一个显式的 `EngineContext`/`World` 里。

---

## 6. 渲染系统：设计、实现、为什么

### 6.1 四层抽象

| 层 | 类 | 职责 | 是否知道后端 |
|---|---|---|---|
| **渲染前端** | `Renderer` / `Renderer2D` | 场景级 API：BeginScene/Submit/DrawSprite/Flush | 否 |
| **静态门面** | `RenderCommand` | 静态转发，持有 `Scope<RendererAPI>` | 否 |
| **后端接口** | `RendererAPI` | Init/SetViewport/Clear/DrawIndexed/DrawLines/SetLineWidth | 接口本身否 |
| **平台实现** | `OpenGLRendererAPI` | 真正的 GL 调用 | 是 |

```mermaid
flowchart LR
  Game["游戏 / Scene"] --> Front["Renderer2D<br/>（前端、批处理）"]
  Front --> Facade["RenderCommand<br/>（静态门面）"]
  Facade --> API["RendererAPI<br/>（后端虚接口）"]
  API --> GL["OpenGLRendererAPI"]
  GL --> GPU["GPU"]
  Front -.->|资源 Create() 工厂| Res["Shader / Texture /<br/>Buffer / VAO / FBO / UBO"]
  Res --> GL
```

**为什么分这么多层？**
1. **可移植**：换 Vulkan/Metal 只改 Platform 层和工厂分支；上层零改动。
2. **可测试/可裁剪**：可以做一个 `NullRendererAPI` 做无头测试。
3. **职责隔离**：前端负责"画什么"（批处理、材质、排序），后端负责"怎么画"（API 调用）。
4. **编辑器复用**：编辑器与游戏共用同一套前端，只是把结果画到 Framebuffer。

### 6.2 资源抽象

所有资源遵循同一模式：

```cpp
class Texture2D {
public:
    virtual ~Texture2D() = default;
    virtual void Bind(uint32_t slot = 0) const = 0;
    // ...
    static Ref<Texture2D> Create(const std::string& path);
};

Ref<Texture2D> Texture2D::Create(const std::string& path) {
    switch (Renderer::GetAPI()) {
        case RendererAPI::API::OpenGL: return CreateRef<OpenGLTexture2D>(path);
        // 未来：Vulkan / Metal / D3D12
    }
}
```

| 资源 | 关键点 |
|---|---|
| `Shader` | `#type vertex` / `#type fragment` 分段；GLSL→SPIR-V→反射/跨编译；`SetInt/Float/Vec3/Mat4`；`ShaderLibrary` 缓存 |
| `Texture2D` | stb_image 加载；`TextureSpecification`（宽高/格式/mip）；`Bind(slot)` |
| `VertexBuffer` | `SetData` 动态更新；`BufferLayout` 值对象 |
| `IndexBuffer` | 32 位索引；`GetCount` |
| `VertexArray` | 拥有多个 vertex buffer + index buffer；属性绑定在 `AddVertexBuffer` 里 |
| `Framebuffer` | `FramebufferSpecification`：attachments、Samples、SwapChainTarget；Resize/ReadPixel/ClearAttachment |
| `UniformBuffer` | 相机 VP 放 binding 0；所有 2D shader 共享 |

**关键设计：`BufferLayout` 是值对象，不是后端对象。**

```cpp
struct BufferElement {
    std::string Name;
    ShaderDataType Type;
    uint32_t Size;
    size_t Offset;
    bool Normalized;
};

class BufferLayout {
    void CalculateOffsetsAndStride();
    // 纯数据 + 迭代器
};
```

属性绑定发生在 `OpenGLVertexArray::AddVertexBuffer`：
- float 类型 → `glVertexAttribPointer`
- int/bool 类型 → `glVertexAttribIPointer`
- Mat3/Mat4 → 多个连续 location + `glVertexAttribDivisor`

> Bedrock 当前把 `VertexLayout::Bind()` 做成后端虚函数（`ogl_vertex_layout.cpp`），并且 Int 也用 `glVertexAttribPointer`。这会把"数据布局"和"GPU 绑定"耦合在一起，应该按 Hazel 的 `BufferLayout` 值对象 + VAO 组装来重构。

### 6.3 Renderer2D：数据导向的批处理器

这是 Hazel 2D 的核心（`Hazel/src/Hazel/Renderer/Renderer2D.cpp`，691 行）。

#### 数据结构

```cpp
struct Renderer2DData {
    static const uint32_t MaxQuads = 20000;
    static const uint32_t MaxVertices = MaxQuads * 4;   // 80000
    static const uint32_t MaxIndices = MaxQuads * 6;    // 120000
    static const uint32_t MaxTextureSlots = 32;

    Ref<VertexArray>  QuadVertexArray;
    Ref<VertexBuffer> QuadVertexBuffer;   // 80000 顶点的大缓冲
    Ref<Shader>       QuadShader;
    Ref<Texture2D>    WhiteTexture;

    uint32_t QuadIndexCount = 0;
    QuadVertex* QuadVertexBufferBase = nullptr;
    QuadVertex* QuadVertexBufferPtr  = nullptr;

    std::array<Ref<Texture2D>, MaxTextureSlots> TextureSlots;
    uint32_t TextureSlotIndex = 1;        // slot 0 = 白纹理

    glm::vec4 QuadVertexPositions[4];

    Renderer2D::Statistics Stats;
    CameraData CameraBuffer;              // mat4 ViewProjection
    Ref<UniformBuffer> CameraUniformBuffer;
};
```

四种顶点：

| 顶点 | 字段 | 用途 |
|---|---|---|
| `QuadVertex` | Position/Color/TexCoord/TexIndex/TilingFactor/EntityID | 精灵/纹理矩形 |
| `CircleVertex` | WorldPosition/LocalPosition/Color/Thickness/Fade/EntityID | SDF 圆 |
| `LineVertex` | Position/Color/EntityID | 调试线/碰撞线框 |
| `TextVertex` | Position/Color/TexCoord/EntityID | MSDF 文字 |

#### 每帧流程

```
BeginScene(camera):
    CameraBuffer.ViewProjection = VP
    CameraUniformBuffer->SetData(...)
    StartBatch():
        QuadIndexCount = 0
        QuadVertexBufferPtr = QuadVertexBufferBase
        TextureSlotIndex = 1

DrawQuad(transform, color/texture):
    if (QuadIndexCount >= MaxIndices) NextBatch()
    for 4 corners:
        ptr->Position = transform * QuadVertexPositions[i]
        ptr->Color / TexCoord / TexIndex / TilingFactor / EntityID = ...
        ptr++
    QuadIndexCount += 6
    Stats.QuadCount++

    // 纹理去重：
    在 TextureSlots[1..TextureSlotIndex) 中线性查找
    找到 → 使用该 slot
    没找到 → 放入空 slot；若满 → NextBatch()

EndScene():
    Flush()
```

`Flush()`：

```
if (QuadIndexCount):
    dataSize = (uint8_t*)QuadVertexBufferPtr - (uint8_t*)QuadVertexBufferBase
    QuadVertexBuffer->SetData(QuadVertexBufferBase, dataSize)
    for i in [0, TextureSlotIndex): TextureSlots[i]->Bind(i)
    QuadShader->Bind()
    RenderCommand::DrawIndexed(QuadVertexArray, QuadIndexCount)
    Stats.DrawCalls++
// Circle / Line / Text 同理，各自独立 Flush
```

#### 为什么快

| 手段 | 效果 |
|---|---|
| 大 VBO + CPU 指针写入 | 不逐精灵创建/绑定缓冲；写入连续内存 |
| 预生成索引缓冲 | 四边形拓扑固定；GPU 复用；省 CPU/内存 |
| 32 个纹理槽 | 减少纹理绑定和 draw call |
| 白色纹理 slot 0 | 无纹理 quad 也走同一 shader，不需要第二套管线 |
| UBO 存相机矩阵 | 不逐 draw 设置 uniform |
| 每类图元一次 draw call | 2 万 quad 可 1 次 draw call 画完 |
| `flat` 插值 TexIndex/EntityID | 整数属性不插值，正确且高效 |
| `switch` 展开 sampler 数组 | 绕开 GLSL 对 sampler 数组动态索引的限制 |
| EntityID 第二输出 | 编辑器拾取不需要 CPU 命中测试 |

#### 着色器要点

`Hazelnut/assets/shaders/Renderer2D_Quad.glsl`：

```glsl
// vertex
layout(location=0) in vec3 a_Position;
layout(location=1) in vec4 a_Color;
layout(location=2) in vec2 a_TexCoord;
layout(location=3) in float a_TexIndex;
layout(location=4) in float a_TilingFactor;
layout(location=5) in int a_EntityID;

layout(std140, binding = 0) uniform Camera { mat4 u_ViewProjection; };

struct VertexOutput { vec4 Color; vec2 TexCoord; float TilingFactor; };
layout(location=0) out VertexOutput Output;
layout(location=3) out flat float v_TexIndex;
layout(location=4) out flat int v_EntityID;

void main() {
    Output.Color = a_Color;
    Output.TexCoord = a_TexCoord;
    Output.TilingFactor = a_TilingFactor;
    v_TexIndex = a_TexIndex;
    v_EntityID = a_EntityID;
    gl_Position = u_ViewProjection * vec4(a_Position, 1.0);
}
```

```glsl
// fragment
layout(location=0) out vec4 o_Color;
layout(location=1) out int o_EntityID;
layout(binding=0) uniform sampler2D u_Textures[32];

void main() {
    vec4 texColor = Input.Color;
    switch (int(v_TexIndex)) {
        case 0: texColor *= texture(u_Textures[0], ...); break;
        // ... 32 个 case
    }
    if (texColor.a == 0.0) discard;
    o_Color = texColor;
    o_EntityID = v_EntityID;
}
```

#### 局限（3D 时要注意）

- 固定 4 顶点图元，不适合任意 mesh。
- 固定上限 2 万 quad；超出分批。
- 单一 shader 管线；没有材质/光照/深度排序。
- 静态单例 + 固定路径；不适合多视口/多渲染器实例。
- Circle 的 `NextBatch` 检查在公开版里被注释掉了（潜在溢出）。
- 文本依赖 MSDF 图集；字体资产路径写死。

### 6.4 相机

| 相机 | 用途 | 投影 |
|---|---|---|
| `OrthographicCamera` / `OrthographicCameraController` | Sandbox 2D | 正交 |
| `SceneCamera` | 运行时实体相机，可在 Ortho/Perspective 间切换 | 两种 |
| `EditorCamera` | 编辑器视口轨道相机 | 透视（FOV 30/45，近远裁剪） |

`EditorCamera` 的操作：
- Alt + 中键：平移（pan）
- Alt + 左键：旋转（yaw/pitch）
- Alt + 右键 / 滚轮：缩放（distance）
- 用 `focalPoint + distance + orientation` 算出 position/view matrix

2D 的 Renderer2D 也接受透视相机（`BeginScene(const Camera&, transform)`），所以 3D 相机可以复用到 2D 前端。

### 6.5 编辑器视口与 GPU 拾取

`Hazelnut/src/EditorLayer.cpp`：

1. 创建 Framebuffer：
```cpp
FramebufferSpecification fbSpec;
fbSpec.Attachments = { RGBA8, RED_INTEGER, Depth };
fbSpec.Width = 1280; fbSpec.Height = 720;
m_Framebuffer = Framebuffer::Create(fbSpec);
```
2. 每帧 `m_Framebuffer->Bind()`，清颜色，`ClearAttachment(1, -1)` 清实体 ID。
3. 场景渲染时每个 draw 都把 `EntityID` 写进 attachment 1。
4. 鼠标位置 `ReadPixel(1, x, y)`：
```cpp
int pixelData = m_Framebuffer->ReadPixel(1, mouseX, mouseY);
m_HoveredEntity = pixelData == -1 ? Entity() : Entity((entt::entity)pixelData, m_ActiveScene.get());
```
5. ImGui 视口：`ImGui::Image(m_Framebuffer->GetColorAttachmentRendererID(), viewportSize, {0,1}, {1,0})`。
6. Gizmo：ImGuizmo 用相机矩阵 + 实体 Transform；`Math::DecomposeTransform` 写回组件。

**为什么用 Framebuffer 而不是直接画到屏幕？**
- 编辑器视口只是 ImGui 布局中的一块区域；Framebuffer 让场景渲染与 UI 布局解耦。
- 支持视口任意缩放、停靠、多视口。
- 支持后处理、拾取、未来的 3D 渲染到纹理。
- 游戏运行时可以画到默认交换链；编辑器画到 Framebuffer。

### 6.6 为什么这么设计（总结）

| 设计 | 理由 |
|---|---|
| 前端 / 门面 / 接口 / 实现四层 | 可移植、可替换、可测试、职责单一 |
| 资源基类 + `Create()` 工厂 + `Ref` | 统一生命周期、共享、未来热重载 |
| `BufferLayout` 值对象 | 数据与 GPU 绑定解耦；便于序列化/反射 |
| Renderer2D 批处理 | 2D 的核心性能来自减少 draw call 和状态切换 |
| Framebuffer 视口 | 编辑器与场景渲染解耦；可扩展后处理 |
| ID attachment 拾取 | 像素级精确，任何形状都适用；实现简单 |
| 静态单例 | 小引擎快速迭代；代价是测试/多实例 |

### 6.7 3D 需要扩展什么

| 能力 | 2D 现状 | 3D 需要 |
|---|---|---|
| 管线状态 | 全局 blend/depth | `PipelineSpecification`：depth test/write、blend、cull、topology、MSAA |
| 材质 | 单一 shader | Material（shader + 参数 + 纹理 + render state） |
| 网格 | 4 顶点 quad | 任意 Mesh（顶点/索引/子网格/蒙皮） |
| 渲染顺序 | 按提交顺序 | 不透明按材质/管线排序；透明按深度排序 |
| 阴影 | 无 | Shadow pass / cascades |
| 光照 | 无 | 方向光/点光/聚光 + PBR + IBL |
| 后处理 | 无 | HDR、tonemap、bloom、SSAO... |
| 剔除 | 无 | 视锥剔除、遮挡剔除（后期） |
| 实例化 | 无 | Instancing / GPU-driven |
| 后端 | OpenGL 4.5 (Win) | Vulkan / Metal / D3D12（macOS GL 4.1 上限） |

**边界原则：**

> **Renderer2D 和 Renderer3D 是两个并列的前端，共享 RHI、资源、相机、Scene。** 不要把 Renderer2D 泛化成万能渲染器；2D 的批处理优化和 3D 的材质/管线/阴影是不同问题。

---

## 7. ECS / Scene

### 7.1 EnTT 模型

- `entt::registry`：组件存储 + 实体生命周期。
- 实体是整数句柄；组件按类型存在稀疏集/池里。
- 视图：`registry.view<Transform, Sprite>()` 返回满足组件组合的实体。
- 分组：`registry.group<Transform>(entt::get<Sprite>())` 对频繁一起访问的组件做缓存友好分组。
- 结构变化（create/destroy/添加删除组件）不能在遍历视图时随意做；需要延迟/命令缓冲。

### 7.2 Entity 薄封装

```cpp
class Entity {
public:
    template<typename T, typename... Args>
    T& AddComponent(Args&&... args);
    template<typename T> T& GetComponent();
    template<typename T> bool HasComponent();
    template<typename T> void RemoveComponent();

    UUID GetUUID();
    const std::string& GetName();
    operator bool() const;
private:
    entt::entity m_EntityHandle{ entt::null };
    Scene* m_Scene = nullptr;
};
```

目的：把 EnTT API 限制在 `Scene/Entity` 内部；游戏/编辑器代码不直接写 `registry.get<T>(e)`。以后换 ECS 只需改这一层。

### 7.3 组件设计

```cpp
struct IDComponent        { UUID ID; };
struct TagComponent       { std::string Tag; };
struct TransformComponent {
    glm::vec3 Translation;
    glm::vec3 Rotation;   // 欧拉角，3D-ready
    glm::vec3 Scale;
    glm::mat4 GetTransform() const;
};
struct SpriteRendererComponent { glm::vec4 Color; Ref<Texture2D> Texture; float TilingFactor; };
struct CircleRendererComponent { glm::vec4 Color; float Thickness; float Fade; };
struct CameraComponent { SceneCamera Camera; bool Primary; bool FixedAspectRatio; };
struct NativeScriptComponent { ScriptableEntity* Instance; ... };
struct TextComponent { std::string TextString; Ref<Font> FontAsset; ... };
struct Rigidbody2DComponent { BodyType Type; bool FixedRotation; void* RuntimeBody; };
struct BoxCollider2DComponent { glm::vec2 Offset/Size; float Density/Friction/Restitution; void* RuntimeFixture; };
struct CircleCollider2DComponent { glm::vec2 Offset; float Radius; ... void* RuntimeFixture; };
```

规律：
- 组件只存**数据**，不存逻辑。
- 序列化数据与运行时对象分离（物理 `void*`）。
- `TransformComponent` 已经是 3D（位置/欧拉角/缩放），2D 只是 z=0。
- `AllComponents = ComponentGroup<...>` 用于复制/序列化时一次性展开。

### 7.4 Scene 生命周期与更新模式

`Scene` 持有 registry、视口尺寸、物理世界、UUID→entity 映射。三种更新：

| 模式 | 入口 | 行为 |
|---|---|---|
| Editor | `OnUpdateEditor(ts, editorCamera)` | 不跑脚本/物理，只渲染场景（Gizmo 在 EditorLayer 里） |
| Simulation | `OnUpdateSimulation(ts, editorCamera)` | 跑物理，不跑脚本 |
| Runtime | `OnUpdateRuntime(ts)` | 跑脚本 + 物理 + 渲染 |

```cpp
void Scene::OnUpdateRuntime(Timestep ts) {
    // 1. 脚本
    for (auto e : registry.view<ScriptComponent>())
        ScriptEngine::OnUpdateEntity(entity, ts);
    for (auto [e, nsc] : registry.view<NativeScriptComponent>().each()) {
        if (!nsc.Instance) { nsc.Instance = nsc.InstantiateScript(); ... }
        nsc.Instance->OnUpdate(ts);
    }
    // 2. 物理
    m_PhysicsWorld->Step(ts, 6, 2);
    for (auto e : registry.view<Rigidbody2DComponent>()) {
        auto& transform = ...;
        b2Body* body = (b2Body*)rb2d.RuntimeBody;
        transform.Translation.x = body->GetPosition().x;
        transform.Translation.y = body->GetPosition().y;
        transform.Rotation.z    = body->GetAngle();
    }
    // 3. 找主相机
    // 4. Renderer2D::BeginScene(camera, transform)
    // 5. 遍历 Sprite/Circle/Text 提交
    // 6. Renderer2D::EndScene()
}
```

### 7.5 运行时对象 vs 序列化数据

物理集成范式（Bedrock 未来接 Jolt 也照这个模式）：

```
组件（可序列化）：
    Rigidbody2DComponent { Type, FixedRotation, void* RuntimeBody }
    BoxCollider2DComponent { Offset, Size, Density, ..., void* RuntimeFixture }

Scene::OnRuntimeStart():
    创建 b2World
    遍历 Rigidbody2DComponent → 创建 b2Body
    按 Collider 组件创建 fixture
    把 b2Body*/b2Fixture* 存回组件的 void*

Scene::OnUpdateRuntime():
    world.Step()
    把 body 的 position/angle 写回 TransformComponent

Scene::OnRuntimeStop():
    删除 world / body / fixture，清空 void*
```

好处：
- Box2D 类型不出现在组件头文件/序列化里；
- 换 Jolt 只需换 Scene 里的适配代码；
- 编辑器可以在没有物理世界时正常编辑/序列化。

### 7.6 当前局限

- 没有父子层级/场景图（3D 必需）。
- 没有 System 抽象；所有更新逻辑塞在 Scene 的 if/else 里。
- 没有资产句柄；`Ref<Texture2D>` 直接进组件；序列化存路径。
- 没有组件反射注册表；序列化和 Inspector 都是手写。
- 没有多线程/系统依赖图/任务调度。

这些是 Bedrock 在 3D 阶段要升级的点（见第 8、10 节）。

---

## 8. 子系统协作蓝图（核心章节）

> 这一节回答"画面、动画、物理、检测、AI、ECS、脚本、序列化怎么沟通、怎么抽象、怎么实现"。
> Hazel 已实现的（ECS/渲染/物理/脚本/序列化）按代码讲；Hazel 没有的（动画/AI/音频/网络）按通用蓝图讲。

### 8.1 四种通信机制（先建立心智模型）

| 机制 | 数据形态 | 频率 | 耦合度 | 典型用途 |
|---|---|---|---|---|
| **组件数据** | ECS 组件（纯数据） | 每帧/每 tick，高频 | 低（只依赖组件类型） | 物理→Transform，Transform→渲染 |
| **事件/消息** | 类型化事件对象/队列 | 低频、离散 | 低（发布/订阅） | 碰撞进出、触发、UI、游戏事件 |
| **服务接口** | 窄接口（虚函数/函数表） | 按需 | 中（依赖接口） | `IPhysicsWorld::Raycast`、`IAudio::Play`、`IAssetManager::Load` |
| **脚本/反射桥** | Entity API、组件注册表 | 按需/每帧 | 中 | 脚本改组件、Inspector、序列化 |

**原则：**
1. 同帧、批量、确定的用**组件**。
2. 不知道谁关心、低频的用**事件**。
3. 外部库/可替换能力的用**接口**。
4. 跨语言/编辑器/存档的用**反射/桥**。
5. 系统之间**不要**互相持有指针直接调用。

### 8.2 中央数据流图

```mermaid
flowchart LR
  OS["OS / GLFW"] --> Input["Input<br/>事件 + 轮询"]
  Input --> Scripts["Scripting<br/>脚本系统"]
  Input --> AI["AI<br/>行为树 / 寻路"]
  Scripts --> AI
  Scripts --> Physics["Physics<br/>刚体 + 碰撞"]
  AI -- "Intent 组件<br/>期望速度/路径/目标" --> Physics
  Physics -- "写 Transform / Velocity" --> ECS[("ECS Registry<br/>Transform, Rigidbody,<br/>Collider, Sprite, Mesh,<br/>Animator, AudioSource...")]
  Physics -- "碰撞/触发器事件" --> EventQ["Event Queue"]
  EventQ --> Scripts
  EventQ --> AI
  Animation["Animation<br/>动画系统"] -- "写骨骼/Transform<br/>或精灵帧" --> ECS
  ECS -- "读 Transform + Renderable" --> Render["Renderer2D / Renderer3D"]
  ECS -- "读 Transform + AudioSource" --> Audio["Audio<br/>音频系统"]
  ECS -- "序列化/反序列化" --> Serializer["SceneSerializer<br/>YAML/JSON + UUID"]
  Render --> GPU["GPU / Framebuffer"]
  GPU --> Editor["编辑器视口<br/>ImGui::Image"]
  Serializer -.->|保存/加载（帧外）| ECS
```

### 8.3 子系统读写契约表

| 子系统 | 读取 | 写入 | 执行阶段 | 备注 |
|---|---|---|---|---|
| **Input** | OS 事件 | InputState（键鼠状态） | 帧首 | 事件 + 轮询双轨 |
| **Scripting** | Components、Input、Entity API | 任意 gameplay 组件 | 逻辑阶段 | 脚本是"用户系统" |
| **AI** | Transform、Perception、NavMesh、Blackboard | Intent（期望速度/路径/目标/状态） | 逻辑阶段（脚本后、物理前） | 不直接改物理 body |
| **Physics** | Transform、Rigidbody、Collider、Intent | Transform、Velocity | 固定步长 tick | 碰撞检测在内部 |
| **Collision Query** | Collider、空间结构 | 查询结果（不写状态） | 物理前后按需 | Raycast/Overlap/Trigger |
| **Animation** | Animator、AnimationClip、参数 | 骨骼局部变换 / Sprite 帧 / 蒙皮矩阵 | 物理后、Transform 传播前 | 根运动可反馈给物理 |
| **Transform 传播** | 局部 Transform、父链接 | 世界矩阵 | 物理/动画后 | 3D 层级必需 |
| **Rendering** | Transform、Camera、Sprite/Mesh/Material、Light | GPU 命令（不写场景） | 渲染阶段 | 纯消费者 |
| **Audio** | Transform、AudioSource、Listener | 音频设备状态 | 渲染前后皆可 | 一次性音效走事件 |
| **UI** | UI 组件/状态 | UI draw data | 渲染前 | 编辑器用 ImGui |
| **Serialization** | 全部组件 + AssetHandle | 文件/内存 | 保存/加载（帧外） | UUID + version |
| **Assets** | AssetHandle | 资产注册表/GPU 资源 | 异步 IO + 主线程发布 | 3D 必需 |
| **Networking（未来）** | 复制组件、输入命令 | 复制状态/命令 | 固定 tick | 服务器权威 |
| **Debug Draw** | Collider、路径、导航网格 | 线/点顶点 | 渲染前 | 通过 Renderer2D 线条 |

### 8.4 一帧的执行顺序（推荐蓝图）

```
【帧首】
 1. OS 事件泵（glfwPollEvents）→ Event 队列
 2. Input 状态刷新（轮询）
 3. 事件派发：先 UI（ImGui），再游戏层；处理窗口事件

【固定步长循环】（accumulator，如 1/60，可多次）
 4. 脚本/游戏逻辑 OnFixedUpdate
 5. AI 决策（读写 Intent）
 6. 物理 Step（碰撞检测 + 响应 + 触发器事件）
 7. 处理物理事件（碰撞进出、触发器）→ 分发给脚本/AI
 8. 动画采样（可选：固定步长或每帧）
 9. Transform 层级传播（local → world）

【可变步长】
10. 相机更新（EditorCamera / gameplay camera）
11. 视锥剔除 / 渲染排序
12. 渲染（不透明 → 透明 → 后处理 → UI）
13. 音频更新（听者/声源位置）
14. 延迟销毁/结构变更提交（Command Buffer）
15. 事件队列清空 / 下一帧

【帧外】
- 保存/加载场景、资产导入、热重载
```

**为什么是这个顺序：**
- 输入必须最先，否则本帧逻辑读到旧状态。
- 脚本/AI 先"决定"，物理后"执行"，避免同一帧内逻辑和物理互相打架。
- 碰撞事件在物理 Step 后立即处理，保证脚本能在本帧响应。
- 动画在物理后，因为物理可能改变根位置；如果动画有根运动，则把位移写回物理下一 tick。
- Transform 层级传播必须在所有"写 local transform"的系统之后（物理/动画/脚本）。
- 渲染只读最终世界矩阵。
- 结构变更（增删实体/组件）延迟到帧尾，避免遍历时失效。

**固定步长 vs 可变步长：**
- 物理、AI 决策、网络 tick 用固定步长，保证确定性/稳定性。
- 渲染、动画采样、相机、UI 用可变步长，保证流畅。
- 物理与渲染之间做插值（render transform = lerp(prev, curr, alpha)），避免抖动。

### 8.5 各子系统的实现蓝图

#### 8.5.1 输入（Hazel 已实现）

- 事件：按下/抬起/滚动/移动；Input：轮询当前状态。
- 输入不直接改游戏状态；它产生 `InputState`，由脚本/相机读取。
- 3D/多平台：抽象 `Input` 接口，平台实现 GLFW/SDL/自定义。

#### 8.5.2 脚本（Hazel 已实现 C# Mono）

- `ScriptComponent` 存类名；`ScriptEngine` 管理程序集、实例、字段。
- 脚本通过 Entity API 读写组件；不直接访问渲染器/物理库。
- 热重载：filewatch 线程检测 DLL 变化 → `SubmitToMainThread` → 重新加载程序集。
- 序列化：脚本字段以 `ScriptFieldMap` 存进场景；Inspector 可编辑。
- 【通用蓝图】脚本也可以是 Lua/WASM/可视化脚本；核心是"脚本 = 一个系统"，通过 Entity API 操作 ECS。

#### 8.5.3 AI（Hazel 未实现）

组件：
```
AIControllerComponent { BehaviorTreeAsset Handle; Blackboard; State; }
NavAgentComponent     { PathHandle; Target; DesiredVelocity; MaxSpeed; }
PerceptionComponent   { SightRange; HearingRange; VisibleTargets; }
```
系统：
```
AISystem:
  读 Transform、Perception、NavMesh
  跑行为树/FSM
  写 NavAgent.DesiredVelocity / Target
CharacterControllerSystem / Physics:
  读 DesiredVelocity → 移动/碰撞
DebugDraw:
  读 NavAgent.Path → Renderer2D::DrawLine
```
关键：
- AI **不直接改 Transform**；它写"意图"，由物理/角色控制器执行。
- 寻路是服务：`INavigation::FindPath(start, end)` → 路径点；NavMesh 构建是编辑器/资产管线的一部分。
- 行为树/状态机是资产（可序列化/可热重载）。
- AI 决策频率可以低于渲染（例如 5–10Hz），用时间片调度。

#### 8.5.4 物理与碰撞检测（Hazel 已实现 2D/Box2D）

- 碰撞检测是物理世界的内部能力：broadphase（AABB tree/grid/SAP）+ narrowphase（SAT/GJK/形状距离）。
- 对外暴露查询接口：
```
IPhysicsWorld:
  Raycast(origin, dir, distance, filter) -> Hit
  Overlap(shape, filter) -> Entity[]
  Step(fixedDt)
  OnCollisionEnter/Stay/Exit(events)
```
- 2D：Box2D；3D：Jolt（Bedrock PROJECT.md 的选择）。
- 触发器 vs 实体碰撞：触发器只发事件，不产生物理响应。
- 调试绘制：读 Collider 组件 → 生成线框 → Renderer 线条通道。
- **碰撞检测不一定等于物理**：可以只做查询（角色控制器、拾取、AI 视线），不模拟刚体。架构上把"查询"放在接口里，把"模拟"放在物理系统里。

#### 8.5.5 动画（Hazel 未实现）

2D 精灵动画：
```
SpriteAnimatorComponent {
  AnimationClipHandle Clip;   // 帧序列 + fps + loop
  float Time; int CurrentFrame;
}
AnimationSystem:
  读 SpriteAnimator + 时间
  写 SpriteRenderer.Texture / UV
  → 渲染读 SpriteRenderer
```
3D 骨骼动画：
```
AnimatorComponent { SkeletonHandle; AnimationClipHandle; float Time; bool Loop; }
SkeletonComponent { BoneHierarchy; BindPoses; BoneLocalTransforms; BoneWorldTransforms; }
SkinningComponent { MeshHandle; SkinMatrices; }
AnimationSystem:
  采样关键帧（平移/旋转/缩放）→ 写 BoneLocalTransforms
  → 计算 BoneWorldTransforms / SkinMatrices
  → 渲染/蒙皮着色器读取
```
关键：
- 动画系统**写 transform/骨骼数据**，不直接调渲染。
- 动画可以并行采样（每个实体独立）；写回要按实体分段，避免竞争。
- 根运动：动画产生的位移可以写回角色的物理输入，而不是直接改 Transform。

#### 8.5.6 渲染（Hazel 已实现 2D）

- 纯消费者：每帧从 ECS 拉取可渲染组件 + 相机。
- 2D：Renderer2D 批处理；3D：Renderer3D + 材质/管线/阴影/后处理。
- 渲染不修改游戏状态；不拥有实体。
- 编辑器：渲染到 Framebuffer → ImGui 显示；拾取用 ID attachment。
- 3D 渲染顺序：不透明（按材质/管线排序）→ 透明（按深度）→ 后处理 → UI。
- 未来：RenderGraph 描述 pass 依赖；多线程命令录制。

#### 8.5.7 音频（Hazel 未实现）

```
AudioSourceComponent { AudioClipHandle Clip; float Volume; bool Loop; bool Spatial; }
AudioListenerComponent { }
AudioSystem:
  读 Transform + AudioSource
  更新声源位置/速度（空间化）
  通过 IAudioDevice 播放/停止
一次性音效：事件 → AudioSystem
```
- 音频设备是服务接口（miniaudio/FMOD）。
- 音频线程通常独立于主线程（混音回调），但**播放请求**从主线程/音频系统提交。

#### 8.5.8 序列化与资产（Hazel 已实现场景 YAML，资产系统未实现）

场景序列化：
```
SceneSerializer:
  Serialize: 遍历 entities → 写 UUID/Tag/各组件
  Deserialize: 读 UUID/Tag → 创建 entity → 读组件
  组件字段手写（或用反射注册表）
  资产引用存路径/AssetHandle
  格式加 version，支持迁移
```
资产系统（【通用蓝图】，Bedrock 应该比 Hazel 公开版做得好）：
```
AssetHandle { UUID; AssetType; }
AssetManager:
  Load<T>(path/handle) -> Ref<T>
  Get<T>(handle)
  registry: handle -> metadata (path, type, state)
Importers: PNG/JPG → Texture2D; glTF → Mesh/Material; WAV/OGG → AudioClip
异步：IO/解码线程 → 主线程/渲染线程上传
热重载：filewatch → 重新导入 → 替换 handle 指向
```
关键：
- 组件存 **AssetHandle**，不存裸 `Ref<Texture2D>`（便于序列化/热重载/异步）。
- 序列化存 handle + 相对路径；运行时解析成资源。
- 3D 资产管理是引擎级工程，不是渲染器的事。

#### 8.5.9 网络（未来）

- 固定 tick；服务器权威。
- 输入命令 → 服务器模拟 → 快照/增量复制 → 客户端插值/预测。
- 复制系统读写带 `Replicated` 标记的组件；不直接调渲染。
- 与 ECS 的关系：网络系统是"另一个写组件的系统"，和物理/脚本并列。

### 8.6 耦合规则（该做什么 / 不该做什么）

**该做：**
- 每个子系统只读写自己声明的组件。
- 用事件通知"发生了什么"，用组件表达"现在是什么"。
- 用接口隔离第三方库（Box2D/Jolt/Mono/miniaudio）。
- 系统执行顺序集中定义在 World/Scene 调度器里。
- 结构变更延迟到帧尾。
- 序列化/编辑器通过组件注册表而不是散落 switch。

**不该做：**
- AI 直接调 `Renderer2D::DrawQuad`（应写组件或 debug draw）。
- 物理直接改 Sprite/UI（只写 Transform/Velocity）。
- Renderer 修改 Transform/组件（只读）。
- 脚本直接持有/调用 Box2D/Jolt 指针（通过 Entity API/查询接口）。
- 组件里存第三方库类型（用 `void*`/句柄隔离）。
- 在 `registry.view` 遍历中创建/销毁实体（用命令缓冲）。
- 让编辑器逻辑进入引擎核心。

### 8.7 Hazel 现状对照

| 协作需求 | Hazel 公开版 | 你需要补的 |
|---|---|---|
| ECS 作为数据总线 | ✅ | 保持；加 System 调度 |
| 渲染消费 ECS | ✅ Renderer2D | 加 Renderer3D |
| 物理写 Transform | ✅ Box2D | 3D 换 Jolt；固定步长 |
| 碰撞事件 → 脚本 | 部分（Box2D 回调未接） | 事件队列 + 分发 |
| 脚本读写组件 | ✅ Mono | 可后置；或 Lua |
| 动画写 Transform/Sprite | ❌ | 精灵动画 → 骨骼动画 |
| AI 写 Intent | ❌ | BT/FSM + NavMesh 服务 |
| 音频消费 ECS | ❌ | miniaudio + AudioSource |
| 序列化读写组件 | ✅ YAML | 加 version/AssetHandle |
| 资产句柄/异步 | ❌ | AssetManager |
| 多线程系统调度 | ❌ | Job System |

---

## 9. 多线程：Hazel 的现状与通用蓝图

### 9.1 Hazel 的事实（有代码依据）

| 事项 | 状态 | 证据 |
|---|---|---|
| 主循环 | 单线程 | `Application::Run` 顺序执行 |
| ECS 更新 | 单线程 | `Scene::OnUpdateRuntime` 直接遍历 |
| 物理 | 单线程 | `m_PhysicsWorld->Step` 在主线程 |
| 脚本 | 主线程 | `ScriptEngine::OnUpdateEntity` 在主线程 |
| 渲染 | 主线程 | GL 调用全部主线程 |
| 主线程任务队列 | ✅ | `Application::SubmitToMainThread` + mutex（`Application.cpp:66`） |
| 任务队列用途 | 脚本热重载 | filewatch 线程 → `SubmitToMainThread`（`ScriptEngine.cpp:156`） |
| 性能插桩 | 可选 | `Instrumentor.h`，`HZ_PROFILE 0` 默认关闭 |
| Job System | ❌ | 无 |
| 渲染线程 | ❌ | 无 |
| 异步资产 | ❌ | 无（纹理同步加载） |
| 并行 ECS | ❌ | 无 |
| 物理线程 | ❌ | 无 |

补充：
- Mono 运行时、GLFW/OS、filewatch 库内部可能有自己的线程，但**不是 Hazel 引擎的并行设计**。
- 公开版唯一的"跨线程"设计就是那个 main-thread queue，而且只服务脚本热重载。

### 9.2 为什么 Hazel 先单线程

1. **教学目标**：先把架构和 2D 闭环讲清楚，线程会掩盖主线。
2. **OpenGL 上下文是单线程的**：多线程渲染在 OpenGL 上收益有限、坑多。
3. **ECS 结构变更**：create/destroy 组件与遍历并发需要额外设计（命令缓冲/snapshot）。
4. **2D 负载**：批处理之后 CPU 瓶颈不明显，过早线程化收益低。
5. **复杂度**：线程会引入同步、内存序、死锁、调试难度，必须在有性能数据后做。

### 9.3 通用多线程蓝图（3D 阶段）

```mermaid
flowchart TB
  subgraph Main["主线程"]
    Input["Input / Events"]
    Game["Scripts / AI / Scene 调度"]
    Struct["结构变更 / 命令缓冲提交"]
    Present["提交渲染命令"]
  end

  subgraph Jobs["Job System（工作线程池）"]
    Cull["视锥剔除"]
    Anim["动画采样"]
    Skin["蒙皮矩阵计算"]
    Particle["粒子 / 物理 broadphase（可选）"]
  end

  subgraph RenderThread["渲染线程（Vulkan/Metal/D3D12 推荐）"]
    Cmd["命令缓冲录制/提交"]
    GPU["GPU 提交 / 呈现"]
  end

  subgraph IO["IO/资产线程"]
    Load["文件读取 / 解码"]
    Upload["上传（渲染线程/主线程）"]
  end

  subgraph PhysicsThread["物理线程（可选）"]
    FixStep["固定步长模拟"]
    Snapshot["快照/插值"]
  end

  Main --> Jobs
  Jobs --> Main
  Main --> RenderThread
  IO --> Upload --> RenderThread
  PhysicsThread --> Snapshot --> Main
```

分层策略：

| 阶段 | 做什么 | 何时 |
|---|---|---|
| **1. 主线程 + 异步 IO** | 资源加载放到 IO 线程，主线程轮询完成队列 | 2D 闭环后立刻可做 |
| **2. Job System** | 任务图/并行 for；用于剔除、动画采样、粒子、蒙皮 | 3D 渲染器出现后 |
| **3. 渲染线程** | 渲染命令录制与提交分离；双缓冲渲染数据 | 切 Vulkan/Metal/D3D12 时 |
| **4. 物理线程** | 固定步长物理 + 快照插值 | 物理负载明显或需要确定性时 |
| **5. 并行 ECS 系统** | 按组件读写集拆分并行；结构变更仍主线程 | 最后，且有 profiler 数据 |

### 9.4 同步机制与规则

| 机制 | 用途 |
|---|---|
| **命令缓冲/延迟队列** | 结构变更、创建/销毁实体 |
| **双缓冲/快照** | 渲染读上一帧世界矩阵；物理/动画写当前帧 |
| **任务依赖图** | 保证系统顺序（如动画后剔除） |
| **fence/barrier** | GPU 资源上传/多帧并行 |
| **原子/无锁队列** | 任务提交、完成通知 |
| **避免锁热点** | 不按实体加锁；按组件数组分段 |

**硬规则：**
1. 结构变更（create/destroy/添加删除组件）只在主线程/帧尾。
2. 渲染 API 调用只在渲染线程（或主线程，取决于后端）。
3. 并行系统只能操作声明过的、互不相交的组件集。
4. 共享数据用只读快照，不共享可变指针。
5. 先 profile 再线程化；不要凭感觉加线程。

### 9.5 Bedrock 的建议顺序

1. **现在**：单线程，先做 2D 闭环；但引入 `SubmitToMainThread` 式队列（将来资产/脚本热重载要用）。
2. **Phase 1**：资源异步加载（IO 线程 + 主线程完成队列）；纹理上传仍在主线程。
3. **Phase 2+**：Job System（任务图 + 并行 for），先用于剔除/动画/粒子。
4. **Vulkan/Metal 时**：渲染线程 + 命令缓冲；OpenGL 阶段不要强上渲染线程。
5. **物理**：先固定步长主线程；有需要再独立线程 + 插值。
6. **并行 ECS**：最后；先保证系统依赖图和组件读写声明清晰。

---

## 10. 工程结构与依赖管理

### 10.1 建议目录布局（Bedrock 目标形态）

```
Bedrock/
├── CMakeLists.txt
├── CMakePresets.json
├── docs/
│   ├── PROJECT.md                # 产品/路线
│   ├── HAZEL_ARCHITECTURE.md     # 本文
│   └── adr/                      # 架构决策记录（可选）
├── bedrock/
│   ├── include/bedrock/          # 公共 API（只暴露稳定接口）
│   ├── src/
│   │   ├── core/                 # Log/Assert/Time/Input/UUID/FileSystem
│   │   ├── event/
│   │   ├── platform/             # Window / GLFW / 文件对话框
│   │   ├── rhi/                  # RendererAPI / 资源抽象
│   │   ├── platform/opengl/      # 后端实现
│   │   ├── render/               # Renderer2D / Renderer3D / Camera
│   │   ├── scene/                # Scene/Entity/Components/Serializer
│   │   ├── assets/               # AssetManager / importers
│   │   ├── physics/              # IPhysicsWorld + Box2D/Jolt
│   │   ├── audio/                # IAudioDevice + miniaudio
│   │   ├── ai/                   # 寻路/BT/FSM
│   │   ├── imgui/                # 编辑器 UI
│   │   └── ...
│   └── third_party/              # FetchContent 缓存/子模块
├── editor/                       # bedrock_editor
├── game/                         # bedrock_runtime / sandbox
└── assets/                       # 内置 shader/字体/测试资产
```

### 10.2 公共 / 私有头边界

- `include/bedrock/` 只放**稳定公共 API**：Application、Layer、Scene/Entity/Components、Renderer 前端、Input、Log、Asset。
- `src/` 内部头不通过 `#include "../src/..."` 暴露给客户端。
- Bedrock 现状：`include/bedrock/application.h` 直接包含 `../src/window.h`、`../src/render/rhi/shader.h` —— 公共/私有边界混乱。建议在 Phase 0 收口。

### 10.3 构建与第三方

- CMake Presets + Ninja（Bedrock 已做）。
- FetchContent 固定版本（GLFW 3.4、spdlog 1.13、glm 1.0.3、ImGui docking）。
- 第三方源码/构建产物不入库；锁版本，记录升级原因。
- 可选：`ccache`、`sccache`、Unity Build（后期）。

### 10.4 版本、测试、性能、文档

| 项 | 建议 |
|---|---|
| 引擎版本 | `PROJECT_VERSION`；公共 API 变更记录 |
| 场景/资产格式 | 格式 `version` 字段 + 迁移函数；UUID 稳定 |
| 测试 | math、序列化、资源加载的单元测试；黄金场景回放 |
| 性能 | 早期加 CPU 计时/统计；3D 前接 Tracy；GPU 计时 |
| 文档 | PROJECT.md（产品/路线）+ 本文（架构）+ ADR（关键决策） |
| CI | macOS/Windows/Linux 至少编译；格式检查；测试 |
| 代码规范 | RAII、`Ref/Scope`、const 正确、禁止裸 owning pointer、断言带消息 |

---

## 11. Bedrock 迁移路线

> 详细验收标准见上一轮对话；这里是索引版。原则：**每个阶段都能跑、能验收，不进入"重构黑洞"。**

| 阶段 | 目标 | 关键交付 | 验收 |
|---|---|---|---|
| **Phase 0 地基** | 修 UB/所有权/事件/输入/时间 | 虚析构、`Ref/Scope`、`Timestep`、`Input`、Overlay、公共头收口 | WASD 移动矩形、resize 正常、ImGui 不吞游戏键 |
| **Phase 1 RHI** | 纹理/FBO/UBO/Shader/Camera | `Texture2D`、`Framebuffer`、`UniformBuffer`、Shader setter、EditorCamera | 纹理矩形 + 相机自由操作 |
| **Phase 2 Renderer2D** | 2D 批处理 | 2 万 quad、32 纹理槽、circle/line、stats | Hazel demo 复刻，1–2 draw call |
| **Phase 3 Scene/ECS** | 场景闭环 | EnTT、组件、`Scene` 三模式、YAML/JSON、UUID、`Scene::Copy` | 存/读场景；Play 副本隔离 |
| **Phase 4 Editor** | 编辑器闭环 | Framebuffer 视口、Hierarchy/Inspector/Content Browser、Gizmo、拾取、Play/Simulate | 摆场景→保存→runtime 跑 |
| **Phase 5 2D 完整** | 物理/文本/音频/资产 | Box2D、MSDF、miniaudio、AssetManager | 小 2D Demo |
| **Phase 6+ 3D** | 场景图/资产/渲染 | 层级、glTF、Renderer3D、PBR、阴影/IBL/后处理、Jolt、动画 | 3D 场景编辑器 + 可玩 Demo |

**Phase 6 的推荐顺序：**
1. 场景图/父子层级 + 世界变换
2. glTF + Mesh/Material/Texture 资产
3. Renderer3D 前向 PBR（albedo/metallic/roughness/normal）
4. 方向光/点光 + Shadow Map + 天空盒/IBL
5. 后处理（tonemap/bloom/SSAO）+ MSAA
6. 视锥剔除、instancing、材质排序
7. Jolt 物理、骨骼动画、粒子
8. 视需要 RenderGraph、多线程命令录制
9. Vulkan/Metal 后端

---

## 12. Hazel 源码阅读清单

按依赖顺序读，每读一块就在 Bedrock 对照实现：

| 顺序 | 文件 | 学什么 |
|---|---|---|
| 1 | `Hazel/src/Hazel/Core/EntryPoint.h` | 入口、`CreateApplication`、日志/性能会话 |
| 2 | `Hazel/src/Hazel/Core/Application.h/.cpp` | 主循环、层、主线程队列、事件入口 |
| 3 | `Hazel/src/Hazel/Core/Layer.h`、`LayerStack.cpp` | 层/Overlay/事件反向派发 |
| 4 | `Hazel/src/Hazel/Core/Window.h`、`Platform/Windows/WindowsWindow.cpp` | 窗口抽象、GLFW 回调→Event |
| 5 | `Hazel/src/Hazel/Events/Event.h`、`ApplicationEvent.h`、`KeyEvent.h`、`MouseEvent.h` | 事件模型、静态类型、Dispatcher |
| 6 | `Hazel/src/Hazel/Core/Input.h`、`Platform/Windows/WindowsInput.cpp` | 轮询输入 |
| 7 | `Hazel/src/Hazel/Renderer/RendererAPI.h/.cpp`、`RenderCommand.h/.cpp`、`Platform/OpenGL/OpenGLRendererAPI.cpp` | 后端抽象/门面 |
| 8 | `Hazel/src/Hazel/Renderer/Buffer.h/.cpp`、`Shader`、`Texture`、`VertexArray`、`Framebuffer`、`UniformBuffer` + OpenGL 实现 | 资源抽象、工厂、布局 |
| 9 | `Hazel/src/Hazel/Renderer/Renderer2D.h/.cpp` + `Hazelnut/assets/shaders/Renderer2D_*.glsl` | **核心：批处理** |
| 10 | `Hazel/src/Hazel/Renderer/Camera.h`、`EditorCamera.cpp`、`OrthographicCamera*.cpp` | 相机/轨道控制 |
| 11 | `Hazel/src/Hazel/Scene/Entity.h`、`Components.h`、`Scene.h/.cpp` | ECS/场景/更新模式 |
| 12 | `Hazel/src/Hazel/Scene/SceneSerializer.cpp`、`Project/*` | 序列化/项目 |
| 13 | `Hazelnut/src/EditorLayer.cpp`、`Panels/*` | 编辑器闭环、拾取、Gizmo |
| 14 | `Hazel/src/Hazel/Scripting/*`、`Physics/Physics2D.h` + Box2D 集成 | 第三方库集成范式（可选） |

读每一块时问三个问题：
1. **所有权**：谁创建、谁销毁、用什么智能指针？
2. **依赖方向**：它知道后端/平台/编辑器吗？该不该知道？
3. **数据流**：它读什么、写什么、在帧序的哪个位置？

---

## 13. 附录：术语与关键文件索引

### 13.1 术语

| 术语 | 含义 |
|---|---|
| RHI | Render Hardware Interface，渲染硬件接口；上层与图形 API 的抽象层 |
| ECS | Entity-Component-System；实体是 ID，组件是数据，系统是逻辑 |
| EnTT | 头文件 ECS 库；Hazel 使用 |
| UBO | Uniform Buffer Object；批量 uniform 数据 |
| FBO | Framebuffer Object；离屏渲染目标 |
| MRT | Multiple Render Targets；一个 pass 输出多张纹理 |
| MSDF | Multi-channel Signed Distance Field；高质量字体渲染 |
| DSA | Direct State Access；OpenGL 4.5 特性 |
| PBR | Physically Based Rendering；基于物理的渲染 |
| IBL | Image Based Lighting；基于环境贴图的光照 |
| Job System | 任务系统/工作线程池 |
| RenderGraph | 渲染图；用 pass/资源依赖描述渲染流程 |

### 13.2 Hazel 关键文件索引

| 主题 | 文件 |
|---|---|
| 应用/主循环 | `Hazel/src/Hazel/Core/Application.cpp` |
| 层 | `Hazel/src/Hazel/Core/Layer.h`、`LayerStack.cpp` |
| 窗口/事件源 | `Hazel/src/Platform/Windows/WindowsWindow.cpp` |
| 事件 | `Hazel/src/Hazel/Events/Event.h` |
| 输入 | `Hazel/src/Hazel/Core/Input.h`、`Platform/Windows/WindowsInput.cpp` |
| 渲染门面/接口 | `Hazel/src/Hazel/Renderer/RendererAPI.h`、`RenderCommand.h` |
| OpenGL 后端 | `Hazel/src/Platform/OpenGL/OpenGLRendererAPI.cpp` 等 |
| 资源 | `Hazel/src/Hazel/Renderer/{Buffer,Shader,Texture,VertexArray,Framebuffer,UniformBuffer}.*` |
| 2D 批处理 | `Hazel/src/Hazel/Renderer/Renderer2D.cpp` |
| 2D shader | `Hazelnut/assets/shaders/Renderer2D_Quad.glsl` 等 |
| 相机 | `Hazel/src/Hazel/Renderer/{EditorCamera,OrthographicCamera,Camera}.*` |
| ECS/场景 | `Hazel/src/Hazel/Scene/{Scene,Entity,Components}.*` |
| 序列化 | `Hazel/src/Hazel/Scene/SceneSerializer.cpp` |
| 编辑器 | `Hazelnut/src/EditorLayer.cpp`、`Hazelnut/src/Panels/*` |
| 物理 | `Hazel/src/Hazel/Physics/Physics2D.h` + `Scene.cpp` 的 Box2D 段 |
| 脚本 | `Hazel/src/Hazel/Scripting/*` |
| 项目 | `Hazel/src/Hazel/Project/*` |

### 13.3 参考

- TheCherno/Hazel：`https://github.com/TheCherno/Hazel`
- Hazel 视频系列：`https://thecherno.com/engine`
- EnTT：`https://github.com/skypjack/entt`
- Box2D：`https://github.com/erincatto/box2d`
- Jolt Physics：`https://github.com/jrouwe/JoltPhysics`
- ImGuizmo：`https://github.com/CedricGuillemet/ImGuizmo`
- Tracy Profiler：`https://github.com/wolfpld/tracy`

---

## 附：一页纸速记

```
引擎分层：
  客户端 → Application/Layer → Scene/ECS → Renderer 前端 → RHI → Platform

数据流：
  Input → Script/AI → Physics(+Collision) → Animation → Transform → Render → GPU
  Physics/Script/Animation 只写组件；Renderer 只读组件。

子系统沟通：
  组件 = 数据总线；系统 = 函数；帧循环 = 调度器；
  事件 = 低频通知；接口 = 外部能力；反射 = 编辑器/序列化。

Renderer：
  前端/门面/接口/实现四层；资源 = 基类 + 工厂 + Ref；
  2D = 批处理（大 VBO + 预生成索引 + 32 纹理槽 + UBO）；
  编辑器 = Framebuffer + ImGui::Image + ID attachment 拾取；
  3D = Renderer3D 并列，共享 RHI/Scene/Resources。

多线程：
  Hazel 公开版单线程（仅 main-thread queue + 可选 profiler）；
  Bedrock 顺序：异步 IO → Job System → 渲染线程（Vulkan/Metal）→ 物理线程 → 并行 ECS。
```
