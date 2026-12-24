# FBO 与 ImGui 集成笔记：原理 + 实现方案

| 字段 | 内容 |
|------|------|
| 文档版本 | 0.1 |
| 日期 | 2026-12-24 |
| 状态 | 参考笔记（对应 `PLAN_2D_EDITOR.md` 的 M4：FBO 视口 + 编辑器面板） |
| 关联 | [`PLAN_2D_EDITOR.md`](PLAN_2D_EDITOR.md) §3.5 / §3.6 / §3.7 |

> 目标：把场景画面渲染到一个可停靠的编辑器 Viewport 面板里，并为后续 Inspector / Hierarchy / 文件管理面板打好 ImGui 帧结构。

---

## 0. 一句话结论（TL;DR）

**FBO 和 ImGui 之间没有技术依赖，交接物只有一张 GL 纹理的 id。**

```
Render2D ──画进──> FBO 的 color attachment 纹理 ──纹理 id──> ImGui::Image() ──> ImGui 画到窗口
```

- FBO 负责“把场景画到离屏纹理而不是窗口上”；
- ImGui 负责“在编辑器 UI 里摆一个窗口/矩形，把这张纹理画进去”；
- 场景的 `Render2D` 和 ImGui 互不知道对方存在；`ImGui::Image` 眼里只有一张普通纹理，就像显示一张 png。

---

## 1. 先分清两个 GL 对象：FBO id 和 纹理 id

| id | 来源 | 角色 |
|----|------|------|
| **FBO id**（`glGenFramebuffers`） | framebuffer object | 只是“附件容器”。只在渲染场景时 `glBindFramebuffer(GL_FRAMEBUFFER, fboId)`，让 draw 写进它挂的附件 |
| **纹理 id**（`glGenTextures`） | 普通 GL 纹理，被 `glFramebufferTexture2D` 挂到 FBO 的 `GL_COLOR_ATTACHMENT0` | 装场景像素；`ImGui::Image` 拿的是**这个 id** |

FBO 在场景画完后就没它的事了：`Unbind()` 切回默认帧缓冲。ImGui 永远只看到纹理 id，不知道它来自 FBO。

### OpenGL 的“默认帧缓冲”与 FBO

- 一个 GL context 只有**一个默认帧缓冲**（编号 `0`），和创建 context 时的窗口/drawable 绑定；格式、双缓冲、深度/模板位、MSAA 采样数在建窗口时（pixel format）定死，不能挂自定义纹理、不能单独 resize、默认只能一个颜色附件。
- 一个 context 可以创建**任意多个 FBO**；每个 FBO 自己挂颜色/深度/模板附件（纹理或 renderbuffer）。任意时刻只有一个 draw framebuffer 生效，`glBindFramebuffer(GL_FRAMEBUFFER, 0)` 切回窗口。
- 多个窗口 = 多个 context，各有自己的默认帧缓冲 0（context 之间可共享纹理等资源，但默认帧缓冲不共享）。启用 `ImGuiConfigFlags_ViewportsEnable` 后拖出的独立面板窗口就是新增的共享资源 context，各自有默认帧缓冲。
- 其他 API 的对应关系：

| API | “默认帧缓冲”等价物 | 渲染目标 |
|-----|----------------------|----------|
| OpenGL | framebuffer 0（特殊对象，绑定窗口） | FBO（任意多，可挂纹理） |
| Vulkan | 无；swapchain image + VkFramebuffer | 普通 VkImage，on/offscreen 统一，present 是最后一步 |
| D3D11 | IDXGISwapChain 的 back buffer RTV | RTV 数组，OM 阶段可同时绑多个 |
| D3D12 | 无；swapchain buffer 是普通资源 | 描述符堆 + command list |
| Metal | CAMetalLayer 的 drawable 纹理（`nextDrawable()`） | MTLRenderPassDescriptor 挂附件 |

现代 API 的趋势：离屏和上屏都是显存里的普通图像，区别只在最后 present 不 present；GL 因为历史包袱才有“特殊的默认帧缓冲”。

---

## 2. 为什么必须用 FBO，而不是直接画到窗口

子窗口的需求拆成两件事：

1. **让场景渲染到一块独立区域** → FBO。场景本来是画到默认帧缓冲上的，改成画到 FBO，就变成了一张纹理。`Render2D` 只认识“当前绑定的 framebuffer + glViewport”，不关心 0 还是 FBO，所以不用改。
2. **把这块区域当成可停靠/拖动/缩放/被遮挡的窗口摆放** → ImGui。窗口边框、标题栏、标签页、Dock 分割线、层级遮挡、裁剪（ImGui 的 clip rect 自动保证不出面板边界）都由 ImGui 提供。

不用 ImGui 的替代方案：

- 自己写 UI 或换别的 UI 库：一样要“画一个贴 FBO 纹理的矩形”，原理完全相同；
- 直接画主帧缓冲：每帧按面板位置 `glViewport + glScissor` 把场景画进窗口的某块区域（旧的 dock central node 做法）。面板一旦浮动、重叠、被别的窗口盖住就出错，重排和裁剪全靠自己算；
- 系统级子窗口 + 各自的 GL context：最重，跨平台坑多。

FBO 本身也是通用工具，无 UI 时同样用于：后处理、小地图、拾取通道、缩略图、截图等。

---

## 3. ImGui 是怎么把这张纹理放进窗口的

### 3.1 immediate mode 与 `Begin` / `End`

ImGui 是 immediate mode GUI：**没有“按钮对象”**，每一帧都重新调用一遍所有控件函数，ImGui 根据这一帧的输入和调用结果重新生成 UI。`ImGui::Begin("Viewport")` / `ImGui::End()` 是“开一个窗口”的一对括号：

- **`Begin`**：按名字找到/创建 ImGui 内部管理的窗口，处理位置、大小、折叠、停靠节点、标签页、标题栏拖拽/缩放；压入“当前窗口栈”，设置裁剪矩形、布局光标、窗口 ID；返回值在窗口折叠/完全被裁掉时为 `false`（此时通常跳过内容，但 **`End` 仍必须调用**）。
- **`Begin` 与 `End` 之间**：每个控件（`Text`、`Button`、`DragFloat3`、`Image`……）**都不立刻画像素**，而是参与布局+交互，并往当前窗口的 `ImDrawList` 追加绘制命令（矩形、文字字形、带纹理的四边形）。
- **`End`**：弹出窗口栈，收尾尺寸、滚动条、Dock 分割线、标签栏等。

之后才真正出像素：

- `ImGui::Render()`：把所有窗口整合成 `ImDrawData`（一堆 draw list，每条命令带纹理）；
- `ImGui_ImplOpenGL3_RenderDrawData()`：遍历 draw list，绑定 ImGui 自己的 shader/VAO，按命令里的纹理 id `glBindTexture` 后 `glDrawElements`。画到当前绑定的 framebuffer —— 也就是 `Unbind` 回默认帧缓冲后的窗口。

### 3.2 `ImGui::Image`

`ImGui::Image(texId, size, uv0, uv1)` 做的事：往当前窗口的 draw list 里追加一条“用 `texId` 贴图的四边形”指令（和按钮用字体图集纹理、图片用图片纹理完全同一套机制）。ImGui 不知道这是场景，它以为在画一张图。

要点：

- 必须在 `Begin` / `End` 之间调用（要往“当前窗口”的 draw list 里加东西）。
- ImGui 1.93 里 `ImTextureID` 是 `ImU64`，直接 `(ImTextureID)(uint64_t)texId`，不用旧版 `(void*)(intptr_t)` 写法。
- FBO 纹理的采样参数由创建 FBO 时设置（`GL_LINEAR` + `GL_CLAMP_TO_EDGE`）；ImGui 后端不会替你改纹理参数。
- UV 翻转：GL 纹理原点在左下，`ImGui::Image` 默认从左上采样，传 `uv0=(0,1), uv1=(1,0)`。

### 3.3 DockingEnable 与 ViewportsEnable

| | `DockingEnable` | `ViewportsEnable` |
|---|---|---|
| 解决 | **同一个 OS 窗口内部**的面板布局 | ImGui 窗口能否离开主窗口变成**独立 OS 窗口** |
| 需要做什么 | 调 `ImGui::DockSpaceOverViewport(...)`（或 `DockSpace`）划停靠区 | 后端自动创建平台窗口；渲染循环里调 `UpdatePlatformWindows` + `RenderPlatformWindowsDefault` |
| 效果 | 贴边停靠、标签页合并、上下/左右分割并可拖动分割线；布局存 `imgui.ini` | 拖出主窗口成独立窗口、跨显示器、可重新停靠（1.90+ 支持跨 viewport 停靠） |
| 不开启 | 每个 `Begin` 窗口只是主窗口里的漂浮矩形 | 面板只能待在主窗口范围内 |

- 编辑器做 FBO + 面板阶段，**必需的是 Docking**；`PassthruCentralNode` 让空着的中央节点不画背景、不挡鼠标。
- `ViewportsEnable` 在 macOS 上有已知的焦点/光标小毛病（拖出的窗口盖住别的程序、点击异常等）。排查窗口交互问题时先关掉它；Docking 不受影响。
- 拖出独立窗口时 ImGui 后端创建的 GLFW 窗口共享 GL 资源，FBO 纹理 id 在那边的 context 里同样可采样。

---

## 4. 每帧的执行流程

### 4.1 两条渲染通道

```
① 场景通道（离屏）
   m_fbo->Bind()                 // glBindFramebuffer(fbo) + glViewport(0,0,w,h)
   RenderCommand::ClearColor(sceneBg); Clear();
   Render2D::BeginScene(camera) / DrawQuad / EndScene   // Render2D 用自己的 shader/VAO
   m_fbo->Unbind()               // glBindFramebuffer(0) + 恢复窗口 viewport

② UI 通道（画到窗口默认帧缓冲）
   ImGui Begin 阶段：NewFrame + DockSpace
     OnImGuiRender:
       Begin("Viewport") → Image(fbo纹理id, size) → End()
       其它面板 Begin("Inspector") … End()                // 同样只写 draw list
   ImGui End 阶段：Render() → RenderDrawData()            // 到这里才真正画像素
```

两个 pass 各用各的 shader/VAO，唯一交接物是 **FBO 的 color attachment 纹理 id**。

### 4.2 引擎侧需要的帧拆分

当前 `ImGuiLayer::OnUpdate` 一次性完成 `NewFrame → … → RenderDrawData`，且作为 overlayer 最后执行，其它层插不进 ImGui API。按 `PLAN_2D_EDITOR.md` §3.5：

- `Layer` 增加 `virtual void OnImGuiRender() {}`（默认空实现，旧层不用改）；
- `ImGuiLayer` 拆成 `Begin()`（`ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame(); ImGui::DockSpaceOverViewport(...)`）和 `End()`（`ImGui::Render(); RenderDrawData; UpdatePlatformWindows; RenderPlatformWindowsDefault`）；
- `Application::Run` 帧序：

```cpp
RenderCommand::ClearColor(...); RenderCommand::Clear();  // 清窗口默认帧缓冲

m_layerStack.OnUpdate();      // 逻辑 + 场景渲染到 FBO
m_imguiLayer->Begin();        // NewFrame + DockSpace
m_layerStack.OnImGuiRender(); // 各层的 ImGui 面板
m_imguiLayer->End();          // Render + RenderDrawData 画到窗口

m_window->SwapBuffers();
```

`Application` 需要保存一个 `ImGuiLayer*`（现在 `PushOverLayer(new ImGuiLayer(...))` 传完就丢指针），或让 `LayerStack` 能返回 overlayer。

`editor` 要 `#include <imgui.h>`：目前 `imgui` 在 `bedrock` 是 `PRIVATE` 链接，editor 拿不到头文件。把 `bedrock/CMakeLists.txt` 里的 `imgui` 挪到 `PUBLIC`（或在 `editor/CMakeLists.txt` 里 `target_link_libraries(editor PRIVATE imgui)`，imgui target 的 include 路径是 PUBLIC 的）。

### 4.3 FBO 尺寸用哪一帧的

面板内容区大小要 `ImGui::Begin` 布局后才知道，而渲染场景需要 FBO 尺寸。两种方案：

**方案 A：上一帧尺寸（推荐先做）**

- `OnUpdate`：按上一帧记录的 `m_viewportSize` resize（如需）+ 渲染场景到 FBO；
- `OnImGuiRender`：`ImVec2 avail = ImGui::GetContentRegionAvail();` 存进 `m_viewportSize` 给下一帧；`ImGui::Image(texId, avail, {0,1}, {1,0})`。
- 简单、无时序耦合；拖动面板边框时画面晚一帧跟上。

**方案 B：本帧尺寸（零滞后，后续优化）**

- `OnImGuiRender` 里先 `Image(...)` 并记录本帧 `avail` → 同层 `OnImGuiRender` 末尾 resize FBO + 渲染场景 → `ImGuiLayer::End()` 的 `RenderDrawData` 再去采样。
- 可行因为 draw list 只记纹理 id，`RenderDrawData` 时才真正采样。
- **硬性前提**：resize 必须对同一纹理对象 `glTexImage2D` 重新分配存储，不能 delete/重建纹理（否则 draw list 里记的是旧 id）。

### 4.4 面板代码草图（方案 A）

```cpp
// ViewportLayer / 以后的 EditorLayer
void ViewportLayer::OnUpdate() {
    if (m_viewportSize.x <= 0 || m_viewportSize.y <= 0) return;

    if (!m_framebuffer) m_framebuffer = Framebuffer::Create({ m_viewportSize.x, m_viewportSize.y });
    else if (尺寸变了)   m_framebuffer->Resize(m_viewportSize.x, m_viewportSize.y);

    m_framebuffer->Bind();
    RenderCommand::ClearColor({ 0.1f, 0.1f, 0.1f, 1.0f });   // 场景自己的背景色
    RenderCommand::Clear();
    RenderScene();                                           // Render2D 调用，不用改
    m_framebuffer->Unbind();
}

void ViewportLayer::OnImGuiRender() {
    ImGui::Begin("Viewport");
    ImVec2 avail = ImGui::GetContentRegionAvail();
    m_viewportSize = { (uint32_t)avail.x, (uint32_t)avail.y };
    if (m_framebuffer) {
        ImGui::Image((ImTextureID)(uint64_t)m_framebuffer->GetColorAttachmentRendererID(),
                     avail, ImVec2(0, 1), ImVec2(1, 0));
    }
    ImGui::End();
}
```

---

## 5. RHI：`Framebuffer` 抽象草案

接口（`render/rhi/framebuffer.h`，与 `Texture2D`/`Shader`/`VertexBuffer` 同一套路）：

```cpp
struct FramebufferSpecification {
    uint32_t width = 0;
    uint32_t height = 0;
    // 2D 视口不需要 depth；以后 3D 再加 depth attachment / samples
};

class Framebuffer {
public:
    virtual ~Framebuffer() = default;
    virtual void Bind() = 0;        // glBindFramebuffer + glViewport(0,0,w,h)
    virtual void Unbind() = 0;      // glBindFramebuffer(0) + 恢复之前的 viewport
    virtual void Resize(uint32_t width, uint32_t height) = 0;
    virtual uint32_t GetColorAttachmentRendererID() const = 0;   // 给 ImGui 的 GL texture id
    virtual const FramebufferSpecification& GetSpecification() const = 0;
    static Ref<Framebuffer> Create(const FramebufferSpecification& spec);
};
```

OpenGL 实现（`platform/opengl/ogl_framebuffer.{h,cpp}`）要点：

1. `glGenFramebuffers`；`glGenTextures` 颜色纹理；`glBindTexture` 后
   `glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr)`（数据传 `nullptr` 的空纹理）。
2. 纹理参数：`GL_LINEAR`（min/mag）+ `GL_CLAMP_TO_EDGE`（wrap s/t）。默认 REPEAT 会在边缘采样出线。
3. `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` → `glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTex, 0)` → `glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE` 断言 → 解绑回 0。
4. `Bind()`：先用 `glGetIntegerv(GL_VIEWPORT, ...)` 保存旧 viewport，再绑 FBO、设 viewport 为 FBO 尺寸；`Unbind()` 恢复。调用方不用自己记 viewport。
5. `Resize(w, h)`：尺寸不变直接 return；变了就 `glBindTexture` + 对**同一纹理对象**再 `glTexImage2D` 新尺寸。FBO 附件不需要重建（也可重新 attach 一次，无害）。
6. `Framebuffer::Create` 按 `GetRenderBackendType()` 分发；`bedrock.h` 里 include 新头。
7. 可选：在 `RenderAPI` 上加 `GetMaxTextureSlots()` 等查询接口，避免 Render2D/编辑器直接调 `gl*`。

**相机**：`OthroCamera` 现在固定 `ortho(-1,1,-1,1)`，FBO 非正方形时画面会拉伸。给相机加 `SetViewportSize(w, h)`（或 zoom），投影按 `halfWidth = halfHeight * w / h` 计算，在 FBO 尺寸变化时同步。

---

## 6. 面板与场景数据流（Inspector 从哪来）

场景数据（CPU 内存里的 ECS：`TransformComponent`、`SpriteRenderComponent` 等）是**唯一的事实来源**，两个消费者：

```
                 ┌─→ RenderSystem → Render2D → FBO → ImGui::Image → 屏幕上的视口画面
 Scene / Entity ─┤
 (entt registry) └─→ Inspector：ImGui 读取组件显示输入框；编辑直接写回组件
```

- **属性面板（Inspector）是纯 ImGui**，画在窗口默认帧缓冲上，不在 FBO 里。FBO 里只有场景像素，没有任何控件/文字。
- 所有面板（Hierarchy、Inspector、文件管理）都是 ImGui 窗口，由 ImGui 的窗口管理统一负责；Viewport 面板特殊之处仅在于内容区是 `ImGui::Image(FBO 纹理)`。
- 选中状态属于编辑器（EditorLayer / EditorState 里的 `Entity m_selected`），不属于 Scene。
- 拖 `DragFloat3` 改的是组件字段 → 下一帧（甚至同帧，因为渲染在 UI 构建之后）Render2D 读到的就是新值。
- 视口里“属于场景的辅助图形”（网格、选中框、gizmo）才用 Render2D 画进 FBO（需要白纹理 + 纯色/tint 支持）。
- 做 Hierarchy / RenderSystem 前，`Scene` 需要补 enTT view / `HasComponent` / `IsValid` / 销毁等接口（目前只有 `CreateEntityWithUUid` 和 `Entity::Add/GetComponent`）。

---

## 7. 踩坑清单

| 坑 | 说明 / 做法 |
|----|-------------|
| 用的是纹理 id 不是 FBO id | `ImGui::Image` 传 `glGenTextures` 的那个 id；FBO id 只在 `glBindFramebuffer` 用 |
| UV 上下颠倒 | `ImGui::Image(..., ImVec2(0,1), ImVec2(1,0))` |
| 纹理环绕参数 | FBO 颜色纹理必须 `GL_CLAMP_TO_EDGE` + `GL_LINEAR` |
| resize 重建纹理 id | 方案 B 下会破坏 ImGui draw list；用同一纹理对象 `glTexImage2D` |
| 面板不可见 | `avail` 为 0/负数时钳到 0，跳过 FBO 渲染，也不要 `Resize(0,0)` |
| 忘了恢复 viewport / 解绑 FBO | `Framebuffer::Bind/Unbind` 成对；否则 ImGui 或后续 draw 会画到 FBO 里 |
| 清屏色串用 | 窗口清屏和 FBO 内清屏是两个颜色；`Application::Run` 每帧会重设窗口的 ClearColor |
| Retina 清晰度 | 需要物理像素时 FBO 尺寸用 `avail * io.DisplayFramebufferScale`（macOS 通常 2），`Image` 显示尺寸仍用 `avail` |
| ImGui 头文件不可见 | editor 需要 `imgui` 的 include 路径（见 §4.2） |
| 多 viewport | 拖出的窗口共享纹理资源，FBO 纹理可直接采样；macOS 有问题时先关 `ViewportsEnable` |
| `RenderDrawData` 前纹理必须画好 | 场景渲染放在 `OnUpdate`（方案 A）或 `OnImGuiRender` 末尾（方案 B），即 `ImGuiLayer::End()` 之前 |

---

## 8. 相关设计结论（前几轮讨论沉淀）

### 8.1 2D 分层不用深度测试

- 深度写入与 alpha blending 冲突：透明 sprite 的 alpha=0 区域和半透明边缘都会写深度，挡住后面的层。整张四边形都会被遮挡，产生“透明区域挖洞”。
- 同 z 的 quad 在默认 `GL_LESS` 下只有第一个能画出来（后面的深度相等被拒）。
- 会打碎合批：不透明/半透明要分开状态，批次中间改不了状态。
- 正确做法：**画家顺序**。每个 sprite 带 `int32_t layer = 0;`（以后可扩展 `(layer, order)`），每帧收集 quad → `std::stable_sort` 按 layer 升序（同 layer 保持提交顺序）→ 再写顶点池合批。CPU 排序微秒级，不破坏批处理。
- 2D pass 关闭深度测试（默认就是关的）；真 3D 场景再加深度缓冲。

### 8.2 纹理槽数量与 shader 数组大小

- 需要查询 `GL_MAX_TEXTURE_IMAGE_UNITS`（片元阶段；不是 `GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS`，也不是 vertex 的）。
- **macOS OpenGL 4.1（Metal 实现）该值是 16**；GL 4.1 core 规范保证的最小值就是 16。
- 实测（clang 写的最小 GL 程序）：`#version 330 core` + `uniform sampler2D u_Textures[32]` 链接失败：
  `ERROR: Implementation limit of 16 active fragment shader samplers (e.g., maximum number of supported image units) exceeded, fragment shader uses 32 samplers`
  `[16]` 链接成功；`#version 410 core` 改版本号不能绕过限制。
- 动态索引 `u_Textures[int(vTexSlot)]` 时，编译器无法知道用到哪些元素，**整个数组都算 active sampler**（只画 1 张纹理也占满 16 个预算）。
- 规则：`shader 数组大小 ≤ 硬件上限`；`CPU 实际使用的槽数 ≤ shader 数组大小`；三者不必严格相等，多声明只是浪费预算。
- 当前方案：shader 固定 `[16]`、`MAX_TEXTURE_SLOTS = 16`；`InitContext` 查询硬件值取 `min(16, queried)` 作为运行时槽上限。以后要在 32 单元的机器用满 32，就动态生成 shader 源（在 `#version` 之后插入 `#define MAX_TEXTURE_SLOTS N` 并改写 shader 里的数组大小）。
- 注意 `glValidateProgram` 不要放在 `GL_LINK_STATUS` 检查之前：它会覆盖 info log，把真正的链接错误盖成 `Validation Failed: Link error: Program is not successfully linked.`。

### 8.3 ImGui 回调顺序与 GL 状态

- `OpenGLRenderContext::Init` 中 `gladLoadGLLoader` 之后 `glEnable(GL_BLEND)` + `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`（GL 状态按 context 保存；不能在静态初始化/构造函数里调 GL，那时 glad 还没加载）。
- ImGui GL3 后端 `RenderDrawData` 会保存/恢复 blend 等状态。

---

## 9. 文件改动地图（FBO 阶段）

| 区域 | 文件 |
|------|------|
| 帧缓冲 RHI | `bedrock/src/render/rhi/framebuffer.h`、`framebuffer.cpp` |
| OpenGL 实现 | `bedrock/src/platform/opengl/ogl_framebuffer.{h,cpp}` |
| 公共头 | `bedrock/include/bedrock.h`（加 `framebuffer.h`） |
| 构建 | `bedrock/CMakeLists.txt`（`imgui` 改为 PUBLIC 链接，供 editor include） |
| 层 / ImGui 帧拆分 | `bedrock/src/layer.h`、`layer_stack.{h,cpp}`、`imgui/imgui_layer.{h,cpp}`、`bedrock/src/application.{h,cpp}` |
| 编辑器 | `editor/src/viewport_layer.{h,cpp}`（持有 `Ref<Framebuffer>`、OnUpdate 渲染进 FBO、OnImGuiRender 画面板；删除旧 quad 成员） |
| 相机 | `bedrock/src/render/rhi/oth_camera.h`（viewport size / zoom ⇒ 投影 aspect） |
| 文档 | `docs/PLAN_2D_EDITOR.md` §3.5 / §3.6 |

---

## 10. 关联文档

- [`PLAN_2D_EDITOR.md`](PLAN_2D_EDITOR.md)：整体里程碑与验收标准（§3.5 ImGui/Layer 关系、§3.6 FBO 离屏渲染、§3.7 拖拽数据流）。
- [`HAZEL_ARCHITECTURE.md`](HAZEL_ARCHITECTURE.md)：渲染器、ECS、帧循环的架构参照。
- [`PROJECT.md`](PROJECT.md)：长期路线。
