# Bedrock 近期实施计划：Scene → 2D 渲染 → 资产 → 编辑器拖拽

| 字段 | 内容 |
|------|------|
| 文档版本 | 0.1 |
| 日期 | 2026-12-18 |
| 状态 | 进行中（P1） |
| 优先级 | **当前最高**，优先于 `PROJECT.md` 中的 M5+ 及 3D 渲染路线 |

> 目标一句话：**编辑器里能看见 assets 目录，把图片拖进视口 → 在落点生成一个 sprite 实体 → 用 Render2D 批量渲染出来，PNG 透明正确。**
>
> 本期继续使用现有 OpenGL RHI（PROJECT.md 里的 Vulkan 路线放到 3D 阶段再评估）。

---

## 0. 验收标准（本期完成时）

1. `editor` 启动后能看到 Asset 面板（目录树 + 文件列表/缩略图）、Viewport、Scene/Hierarchy 面板。
2. 把 `assets/` 里一张 png 拖进 Viewport，在鼠标落点生成 entity，并立即被渲染出来。
3. 多张 sprite 在同一批次内绘制，半透明 PNG 边缘正确混合、不出现黑框。
4. 往 `assets/` 放入新图片时自动生成 `.meta`，并出现在 Asset 面板中。
5. 视口停靠/改变大小时画面比例正确，不拉伸。

---

## 1. 现状盘点（2026-12-18）

已能编译通过（`build/macos-arm64-debug`），已有：

- **RHI**：`RenderCommand` / `Render` 门面、OpenGL 后端、`Render::Submit(vao, shader, texture, transform)`；`editor/src/viewport_layer.cpp` 里硬编码一个 quad。
- **Scene 草稿**（未参与编译）：entt registry、`Entity` 包装、`IDComponent` / `TagComponent` / `TransformComponent` / `SpriteRenderComponent`。
- **Asset 基础**：UUID、`.meta` 旁挂文件读写（`FileSystem`）、macOS FSEvents `FileWatcher`（只处理 `Add`）、`Texture2DAssetImporter`（stb_image）。
- **ImGui**：`ImGuiLayer` 仅 DockSpace + `ShowDemoWindow`。
- **Render2D 草稿**（未参与编译）：`bedrock/src/render/rhi/render2d.h` 只有结构声明。

### 已知阻塞 / 坑（开工前先处理）

| 位置 | 问题 |
|------|------|
| `bedrock/CMakeLists.txt` | 没有 glob `scene/` 目录，`scene.cpp` 根本没编进来 |
| `render2d.h` | `#include "vertex_array.h""` 多了一个引号；`std::array<MAX_TEXTURE_SLOTS, Ref<Texture2D>>` 模板参数写反；`Render2DData` 没挂到类上 |
| `AssetManager::GetAsset` | 用 `m_assets[id]`，查不到会插入空指针，应 `find` |
| `AssetManager::AddAsset` | import 后没存进 `m_assets`，也没和 meta 的 UUID 关联 |
| `asset.cpp` / `manager.cpp` | `GetAssetImporter` 返回 nullptr，和 `m_importers` 是两套机制，需统一 |
| 启动扫描 | watcher 只捕获启动后新增，`assets/default.shader`、`Lenna.jpg` 目前没有 `.meta`；启动时需要扫描补齐 |
| meta 路径基准 | 监听事件给的是绝对路径，meta 里应统一存相对 `assets/` 根的路径 |
| `Texture2D` | 文件路径版 `Create` 返回裸指针、内存版返回 `Ref`，所有权不统一；缺 `GetRenderId()` / 宽高（缩略图需要）；`Texture2DAsset` 缺 `GetTexture()` |
| Shader 资产 | 没有 `ShaderAsset` / importer |
| `ImGuiLayer` | `NewFrame` + `Render` 都在 `OnUpdate` 里，且它是 overlayer 最后执行，其他 layer 插不进 UI |
| `OthroCamera` | 固定 `ortho(-1,1,-1,1)`，不按视口宽高比，resize 不更新 |
| 渲染状态 | 没有开 blending，深度测试状态未明确；PNG 带 alpha 会出问题 |

---

## 2. 里程碑（按优先级）

依赖关系：M1 最小、先做；**M2 与 M3 互不依赖，可互换**；M4 依赖 M2（asset 查询）和 M3（相机坐标换算）。

### M1 — Scene 驱动渲染

- `bedrock/CMakeLists.txt` 增加 `scene/*.cpp` 的 glob。
- `Scene` / `Entity` 补齐：`IsValid`、`HasComponent`、`GetComponent` const 版、entity 销毁时从 `m_entities` 移除、遍历接口（`entt::view`）、`Scene::Update`。
- 新增 **RenderSystem**：遍历带 `TransformComponent` + `SpriteRenderComponent` 的实体 → 生成 model 矩阵 → 提交渲染。
- 摄像机从 `ViewportLayer` 收进 Scene（或 `CameraComponent`）。
- `TransformComponent` 建议改用 `glm::vec3` 并缓存矩阵。

**验收**：`ViewportLayer` 不再硬编码 quad，场景里放一个带 sprite 组件的 entity 就能画出来。

### M2 — 资产管理收口

- `AssetManager` 修正 `GetAsset`（`find`，失败返回空并报错）；`AddAsset` 走完 import → 存入 `m_assets` → 关联 meta UUID。
- 统一 importer 机制（去掉 `GetAssetImporter` 那套空实现）。
- 启动时递归扫描 `assets/`，缺 `.meta` 的普通文件补生成 meta（跳过 `.meta` / `.tmp`）。
- meta 中 path 统一为相对 `assets/` 根。
- 新增 `ShaderAsset` / `ShaderAssetImporter`。
- `Texture2D` 统一所有权（返回 `Ref`），暴露 `GetRenderId()`（或 `GetNativeHandle()`）与宽高；`Texture2DAsset::GetTexture()`。
- Delete 事件从缓存移除（Modify 热重载可后置）。

**验收**：任意时刻 `AssetManager::GetAsset(metaUuid)` 能拿到已导入的 texture / shader 资产。

### M3 — Render2D 批处理 + 相机 + 混合

- 实现 `Render2D`：`BeginScene(camera)` / `DrawQuad(texture, transform, tint)` / `EndScene()`（接口以实际设计为准），内部见 §3 设计。
- `OthroCamera` 按视口宽高比计算正交投影，支持设置视口尺寸 / 缩放 / 移动；resize 时更新。
- 开启 alpha blending；2D 关闭深度测试。

**验收**：一屏几十上百个 sprite 在一个 draw call 内画完；PNG 透明正确；窗口/视口拉比例不变形。

### M4 — 编辑器 UI + FBO 视口 + 拖拽

- ImGui 帧顺序重构（方案见 §3.5），`EditorLayer` 绘制各面板。
- Viewport 面板：FBO 离屏渲染 → `ImGui::Image` 显示；面板尺寸变化重建/调整 FBO 并通知相机。
- Asset 面板：目录树 + 文件列表（跳过 `.meta` / `.tmp`），图片显示缩略图。
- Scene/Hierarchy 面板（entt view 列出实体）+ 基础 Inspector（Transform）。
- 拖拽链路（数据流见 §3.7）：Asset 面板 `BeginDragDropSource` 放 UUID payload → Viewport `BeginDragDropTarget` 接收 → 鼠标屏幕坐标反算世界坐标 → 创建 entity（Transform + SpriteRenderComponent）。

**验收**：满足 §0 的 5 条。

---

## 3. 关键技术设计（讨论结论）

### 3.1 quad 顶点池与批次

- 预分配 VBO 容量 = N quads × 4 顶点 × 顶点大小（position / color / uv / texIndex…）。
- 预分配 IBO 容量 = N × 6 uint32，内容固定：`0,1,2, 2,3,0, 4,5,6, 6,7,4, ...`，永不修改，只描述「第 k 个 quad 用哪 4 个顶点」。
- 维护 `m_QuadVertexPtr`（当前写入位置）和 `m_IndexCount`。
- 提交前在 CPU 上用 model 矩阵把顶点变换到世界/裁剪空间写入 VBO，shader 只乘 `u_ViewProjection`，整批共享同一组 uniform。
- `DrawQuad`：容量/索引/纹理槽够 → 写 4 个顶点、`m_IndexCount += 6`；不够 → 先 `Flush()` 再写。
- `Flush()`：
  1. `glBufferSubData(GL_ARRAY_BUFFER, 0, m_VertexCount * vertexSize, base)` 只上传用到的区间；
  2. 按当前纹理槽绑定纹理，`DrawIndexed(m_IndexCount)`；
  3. 重置：顶点指针回池头、`m_IndexCount = 0`、纹理槽索引回 1（slot 0 是白纹理）。**下一批从池子头部（索引 0）重新开始填**，VBO 复用。
- 触发 Flush 的时机：顶点/索引容量满、纹理槽满、EndScene（未来多 shader 时再加「shader 变化」）。
- 覆盖同一个 VBO 可能让 CPU 等上一批 draw 读完：初版单 buffer 跑通即可，优化时再做双/三缓冲轮转或 buffer orphaning。

### 3.2 多纹理绑定

- 一个 draw call 只有一个 shader，而 `sampler2D` 一次只读一张纹理；要把不同贴图的 sprite 合进同一 draw call，需要**多个纹理单元同时绑定**。
- fragment shader：`uniform sampler2D u_Textures[32];`，片元里 `texture(u_Textures[int(v_TexIndex)], v_TexCoord)`。顶点属性都是 float，所以 `texIndex` 以 float 传入再取整。
- 初始化时在 program 激活状态下上传一次数组 uniform `u_Textures = {0,1,...,31}`，含义是「数组第 j 项读第 j 号纹理单元」。
- **slot 0 留白**：绑定 1×1 全白纹理；纯色 quad 用 slot 0，shader 不需要分支。
- 批次内维护 `m_TextureSlots[]`（存 `Ref<Texture2D>`）与 `m_TextureSlotIndex`（从 1 开始）：
  - `DrawQuad(texture)` 先在已有槽里线性查找同一张纹理 → 找到复用索引；
  - 没找到且有空槽 → 占新槽，顶点写该索引；
  - 槽满 → Flush、重置后从 slot 1 重新开始。
- 真正的 GL 绑定在 Flush 时做：遍历 `0..slotIndex` 逐个 `glActiveTexture(GL_TEXTURE0 + i)` + `glBindTexture`。
- 硬件上限查 `GL_MAX_TEXTURE_IMAGE_UNITS`（GL 4.1 保证 ≥16，桌面常见 32，**macOS 上可能是 16**），取 `min(32, query 结果)` 作为槽数上限，不要硬写 32。

### 3.3 Blending

- 不开 blending 时 GPU 直接覆盖 framebuffer，alpha 不参与 → PNG 中 alpha=0 的像素会把 RGB 里存的颜色（通常黑色/脏数据）当作不透明像素画出来，出现黑块；半透明边缘变硬边。
- 开启后：`结果 = 源颜色 * 源alpha + 背景颜色 * (1 - 源alpha)`。
- `RenderAPI` 初始化时设置：
  ```cpp
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  ```
- 2D 按提交顺序从后往前画（批渲染天然保序），**关闭深度测试/深度写入**，否则半透明互相遮挡会出错。

### 3.4 相机与视口比例

- 正交投影：
  ```
  halfHeight = zoom;
  halfWidth  = halfHeight * (viewportWidth / viewportHeight);
  ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, near, far);
  ```
- 更新触发点是**视口渲染区域尺寸**（用 FBO 后是 FBO 尺寸，不是窗口尺寸）。
- 同一套参数后面用于拖拽：鼠标屏幕坐标 → 世界坐标反算。

### 3.5 ImGui 与 Layer 的关系

- 场景渲染走自己的 RHI / Render2D；ImGui 只画编辑器 UI 外壳，两者互不依赖。
- 现状问题：`ImGuiLayer` 在 layer 栈最后、内部一次性完成 `NewFrame` + `Render`，其他 layer 的 `OnUpdate` 在其之前无法调用 ImGui API。
- 方案：
  - `Layer` 增加带空默认实现的 `OnImGuiRender()`（引擎层不依赖 ImGui）；
  - `ImGuiLayer` 拆出 Begin/End，由 Application 帧循环安排为：场景层 `OnUpdate` → `ImGui NewFrame` → 各层 `OnImGuiRender` → `RenderDrawData`；
  - 仅编辑器的 `EditorLayer`（或各 Panel）真正写 ImGui 代码，`bedrock` 给 game 用时无需关心 ImGui。
- 不自己手写 UI 面板：字体、文本布局、输入框、树形目录、滚动、停靠、拖拽 payload 协议都由 ImGui 提供，自研属于几周的支线任务。

### 3.6 FBO 离屏渲染

- 现状场景直接画进默认帧缓冲（窗口后缓冲），无法嵌入可停靠/缩放的面板。
- FBO 流程：
  1. 创建 FBO，挂 color texture 附件（`GL_RGBA8`，尺寸 = Viewport 面板尺寸），可选 depth renderbuffer；
  2. 渲染场景前 `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` + `glViewport(0, 0, w, h)`；
  3. 渲染后 `glBindFramebuffer(GL_FRAMEBUFFER, 0)`；
  4. ImGui 面板里 `ImGui::Image((ImTextureID)(intptr_t)colorTexId, panelSize)`；
  5. 面板尺寸变化时重建/重设纹理尺寸，并通知相机更新投影。
- 相比 `glViewport` 画到 Dock 中央节点：面板停靠/移动天然正确、内容裁剪在面板内、后续后处理/拾取/截图可用。
- 在 RHI 增加 `Framebuffer` 抽象及 OpenGL 实现。

### 3.7 拖拽数据流（Asset 面板 → Viewport → Scene）

```
ImGui 拖拽条目 payload: UUid（或相对路径）
  → Viewport BeginDragDropTarget 接受
  → 鼠标屏幕坐标 → 视口内坐标 → 相机反算世界坐标
  → path 相对 assets 根 → FileSystem::ReadMeta → uuid → AssetManager::GetAsset(uuid)
  → Texture2DAsset::GetTexture()
  → Scene::CreateEntityWithUuid（或新 uuid）+ TransformComponent(position)
    + SpriteRenderComponent{ texture }
```

---

## 4. 文件改动地图

| 区域 | 文件 |
|------|------|
| 构建 | `bedrock/CMakeLists.txt`（scene glob） |
| Scene | `bedrock/src/scene/{scene.h,scene.cpp,component.h}`，新增 `render_system` 之类 |
| Render2D | `bedrock/src/render/rhi/render2d.{h,cpp}`，shader `assets/` 下的 batch shader |
| 相机 | `bedrock/src/render/rhi/oth_camera.h`（考虑补 resize / zoom 接口） |
| 资产 | `bedrock/src/asset/{manager,asset,texture_asset}.{h,cpp}`，新增 `shader_asset` |
| 纹理/帧缓冲 | `bedrock/src/render/rhi/{texture,framebuffer}.h` + `platform/opengl/ogl_*.{h,cpp}` |
| 层 / UI | `bedrock/src/layer.h`、`bedrock/src/imgui/imgui_layer.{h,cpp}`、`bedrock/include/bedrock/application.h`、`bedrock/src/application.cpp` |
| 编辑器 | `editor/src/`（EditorLayer / AssetPanel / ViewportPanel / ScenePanel） |

---

## 5. 本期不做（避免发散）

- 场景序列化存盘 / 加载（放 M4 之后）
- 资产热重载（Modify / Delete 事件完善）
- 3D、光照、Vulkan 后端
- Undo/Redo、Prefab、多选、gizmo
- 音频 / 物理 / AI / 网络（按 `PROJECT.md` 后续里程碑）
