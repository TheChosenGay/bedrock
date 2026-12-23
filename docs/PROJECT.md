# Bedrock（磐石）项目文档

| 字段 | 内容 |
|------|------|
| 项目名称 | **Bedrock** |
| 中文名 | 磐石 |
| 定位 | 跨平台 C++ 游戏引擎 + 场景编辑器，五脏俱全、可支撑自研游戏 |
| 目标平台 | macOS / Windows / Linux（后期可扩展 iOS） |
| 文档版本 | 0.3 |
| 状态 | 规划中 |

---

## 1. 愿景

做一套**个人可维护、架构干净、子系统齐全**的跨平台引擎，能直接支撑自己做游戏，而不是只有「能画三角形的渲染器」。

### 产品形态

| 产物 | 作用 |
|------|------|
| **Engine Core** | 渲染、音频、碰撞/物理、网络、AI、场景、资源……共用核心，零 UI 依赖 |
| **Editor** | 摆场景、改组件、预览、调试各子系统 |
| **Runtime / Game** | 加载同一套资产与场景，发布可玩包 |

### 「五脏俱全」子系统范围

| 子系统 | 目标能力（支撑做游戏） |
|--------|------------------------|
| **Rendering** | 网格、材质、相机、基础光照；可扩展后处理 |
| **Audio** | 2D/3D 音效、BGM、监听者、简单混音 |
| **Collision / Physics** | 碰撞检测 → 刚体动力学（分层推进） |
| **Networking** | 可靠/不可靠传输、会话、复制/同步骨架 |
| **AI** | 寻路、行为树/状态机、群体/转向（玩法 AI，非机器学习） |
| **Scene / ECS** | 实体组件、场景序列化、编辑器与 Runtime 共用 |
| **Assets** | 统一加载与热重载（后期） |
| **Scripting（后期）** | Lua 等，玩法热迭代 |

原则不变：

> 先做出「编辑器摆场景 → 存盘 → Runtime 能跑」的闭环，再按依赖顺序把子系统长齐。  
> 不对标 Unity/Unreal 的体量，但对标「能独立做完一款中小体量游戏」。

---

## 2. 命名与品牌

| 用途 | 名称 |
|------|------|
| 产品 / 仓库名 | `Bedrock` |
| 中文名 | 磐石 |
| 引擎库 target | `bedrock_engine` |
| 编辑器可执行文件 | `bedrock_editor` |
| 播放器可执行文件 | `bedrock_runtime` |
| 命名空间 | `bedrock::` |
| 宏前缀 | `BD_` |
| 资产扩展名（暂定） | `.bdscene` / `.bdasset`（早期可用 `.json`） |

---

## 3. 架构总览

```
┌──────────────────────────────────────────────────────┐
│                   bedrock_editor                     │
│  Hierarchy · Inspector · Viewport · 调试面板         │
└──────────────────────────┬───────────────────────────┘
                           │ 共用 API / 场景与组件序列化
┌──────────────────────────▼───────────────────────────┐
│                   bedrock_engine                     │
│  scene/ECS · assets · serialize · math · core        │
│  ┌─────────┬─────────┬──────────┬─────────┬────────┐ │
│  │ render  │  audio  │physics/  │ network │   ai   │ │
│  │ (RHI)   │         │collision │         │        │ │
│  └────┬────┴────┬────┴────┬─────┴────┬────┴───┬────┘ │
│       │         │         │          │        │      │
│  ┌────▼─────────▼─────────▼──────────▼────────▼────┐ │
│  │              platform（窗口/输入/文件系统/时间）   │ │
│  └─────────────────────────────────────────────────┘ │
└──────────────────────────┬───────────────────────────┘
                           │
┌──────────────────────────▼───────────────────────────┐
│                  bedrock_runtime / games             │
└──────────────────────────────────────────────────────┘
```

### 依赖方向（无环）

```
editor / runtime / games
        ↓
   bedrock_engine（scene 编排各系统）
        ↓
  render │ audio │ physics │ network │ ai
        ↓
     platform / rhi（仅 render 依赖 rhi）
```

- **scene** 持有实体与组件，每帧调度各 System  
- **各子系统只依赖 core/math/platform（及自身接口）**，互不直接耦合；需要交互时通过组件数据或事件/消息  
- 例如：AI 写「期望速度」→ Physics 读入并积分；Network 复制 Transform，不直接调 Renderer

### 硬性约束

1. **引擎核心不得依赖编辑器**
2. **平台差异只落在 `platform/`、`rhi/`、各子系统的 OS 适配层**
3. **场景与资源格式由引擎定义**，编辑器与 Runtime 共用加载器
4. **每个子系统先定稳定接口（抽象），再选具体实现（可替换）**
5. **可选链接**：游戏若不需要网络/AI，可不注册对应 System（接口仍在，实现可裁剪）

### 编辑器策略

| 阶段 | 形态 | 说明 |
|------|------|------|
| A | 同进程：引擎 + Dear ImGui + 视口 | 迭代最快；可加 Physics/Audio/Net 调试窗 |
| B | 编辑器与 Runtime 分进程 + IPC | 崩溃隔离 |

---

## 4. 技术选型

### 基础设施

| 模块 | 选择 | 备注 |
|------|------|------|
| 语言 | C++17（可逐步 C++20） | |
| 构建 | **CMake ≥ 3.20** 生成工程，**Ninja** 编译 | 日常入口是 CMake Presets：`cmake --preset` + `cmake --build --preset` |
| 窗口与输入 | **GLFW 3.4** | 只负责桌面窗口、输入、Vulkan surface。音频走 miniaudio。头文件不出 `platform/` |
| 数学 | glm | |
| ECS | 自研精简 → 不够再 EnTT | |
| 序列化 | nlohmann/json → 自定义二进制 | |
| 编辑器 UI | Dear ImGui | |
| 日志 | spdlog 或薄封装 | |
| 包管理 | `third_party` 或 vcpkg | 统一一种 |

### 子系统选型

| 子系统 | 当前倾向 | 备选 | 说明 |
|--------|----------|------|------|
| **Render** | Vulkan + MoltenVK | 后期 Metal / D3D12 | 单一后端先打穿三端 |
| **Audio** | **miniaudio**（单头文件） | FMOD | 与窗口库分开；商业音效再换 FMOD |
| **Collision** | 自研：AABB / Sphere / Capsule + 宽相（网格或 sap） | | 先检测、触发器、射线 |
| **Physics** | **Jolt Physics** | Bullet | 碰撞站稳后再接刚体；Jolt 现代、可嵌入 |
| **Network** | **GameNetworkingSockets**（Valve）或 **ENet** | Asio 自研协议 | 先 UDP 会话 + 可靠性分层；复制层自研薄封装 |
| **AI · 寻路** | 自研导航网格 / 路点 + A* | Detour/Recast | 小场景先路点，大场景再 Recast |
| **AI · 行为** | 自研 Behavior Tree + FSM | | 数据驱动，可序列进场景 |
| **AI · 移动** | Steering（seek/flee/avoid） | | 与 Physics 速度接口对接 |
| **Scripting** | 后期 **Lua**（sol2） | AngelScript | MVP 用 C++ 组件 |

### 渲染路线

1. 单一 Vulkan（Mac = MoltenVK）  
2. 可选抽象 RHI，补 Metal / D3D12  
3. 不用 OpenGL 作长期主路径  

### AI 范围界定

本文 **AI = 游戏玩法 AI**（NPC 决策、寻路、群体）。  
**机器学习 / LLM 驱动 NPC** 不在核心引擎范围；若需要，作为游戏层插件，不进 `bedrock_engine` 主路径。

---

## 5. 仓库结构

```
Bedrock/
├── README.md
├── CMakeLists.txt
├── docs/
│   └── PROJECT.md
├── engine/
│   ├── CMakeLists.txt
│   ├── include/bedrock/
│   │   ├── core/
│   │   ├── math/
│   │   ├── platform/
│   │   ├── rhi/
│   │   ├── render/
│   │   ├── audio/
│   │   ├── physics/          # collision + dynamics
│   │   ├── network/
│   │   ├── ai/
│   │   ├── scene/
│   │   ├── assets/
│   │   └── serialize/
│   └── src/                  # 与 include 镜像
├── editor/
├── runtime/
├── games/
│   └── sandbox/              # 验收：渲染+音+撞+简单 AI；后期加局域网
├── assets/
└── third_party/
```

---

## 6. 核心模块职责

| 模块 | 职责 | 非职责 |
|------|------|--------|
| `core` | 日志、断言、时间、事件总线（可选）、Job 雏形 | 玩法规则 |
| `math` | 向量、矩阵、四元数、AABB/Ray | 物理积分 |
| `platform` | 窗口、输入、文件系统、线程、计时。窗口与输入的具体实现是 GLFW | 渲染 API、套接字细节可下沉到 network。GLFW 头文件不出现在本模块之外 |
| `rhi` | GPU 设备、资源、管线、命令 | 材质语义、场景 |
| `render` | 相机、可见物提交、光照、调试线框 | 物理形状编辑 UI |
| `audio` | 裁剪解码、声源、Listener、总线音量 | 做曲、复杂 DSP 宿主 |
| `physics` | 碰撞查询、触发器、刚体、简单约束 | 布料、破坏（后期） |
| `network` | Socket 抽象、会话、RPC/复制骨架、时钟同步雏形 | 专用服务器完整框架（可后置） |
| `ai` | 寻路、BT/FSM、Steering、黑板 | 机器学习训练 |
| `scene` | Entity、组件、System 调度、世界生命周期 | ImGui 面板 |
| `assets` | 统一 URI 加载 mesh/tex/audio/bt 资产 | CDN / 下载器 |
| `serialize` | 场景与组件读写、version | 资源 Diff 工具 |
| `editor` | 面板、选中、gizmo、子系统调试视图 | 游戏规则 |

### 子系统接口原则（可替换）

每个子系统对外只暴露窄接口，例如：

- `IAudioDevice`：`play` / `stop` / `setListener`
- `IPhysicsWorld`：`raycast` / `overlap` / `step`
- `INetTransport`：`send` / `poll` / `connect`
- `INavigation`：`findPath`

实现可换成第三方库，**游戏代码与场景组件依赖接口，不依赖具体库头文件**。

---

## 7. 里程碑划分

> **当前优先（2026-12-18 起）**：先完成 2D 渲染 + 编辑器闭环（Scene → 资产管理 → Render2D 批处理 → 编辑器 UI/FBO 拖拽），详见 [`PLAN_2D_EDITOR.md`](PLAN_2D_EDITOR.md)。下表中的 M5+ 与 3D/Vulkan 路线在本期之后再推进。

### M0–M4：地基 + 可编辑闭环（不变）

**验收**：编辑器摆 Mesh → 存场景 → Runtime 播放；至少 Mac + Win。

含：窗口输入、Vulkan 基础渲染、ECS 精简、序列化、ImGui 三件套。

### M5：Audio（可听）

- miniaudio 集成；`AudioSource` / `AudioListener` 组件  
- 2D BGM + 3D 衰减音效  
- 编辑器：试听、音量  
- Sandbox：走路脚步 / 拾取音  

### M6：Collision（可碰）

- Shape：Sphere / Capsule / AABB（OBB 可后加）  
- 宽相 + 窄相；Raycast / Overlap  
- `Collider` + Trigger 回调（进/出）  
- 调试：线框碰撞体  
- **尚无完整刚体也可**：先角色 Controllers 用「检测 + 自行位移」  

### M7：Physics（可推）

- 接入 Jolt（或等价）；刚体、重力、简单碰撞响应  
- 与 M6 查询 API 对齐或由其实现  
- Sandbox：箱子堆叠 / 推箱子  

### M8：AI（可动）

- 路点或简单 Nav；A*  
- FSM + 行为树（序列/选择/条件）  
- Steering 与移动接口  
- 编辑器：路点编辑、BT 调试（只读树状态即可）  
- Sandbox：巡逻 → 发现玩家 → 追击  

### M9：Network（可联）

- 传输层（ENet 或 GNS）：连接、可靠/不可靠通道  
- 时钟与快照 / 状态同步骨架（先「主机权威」）  
- 复制：Transform + 少量组件  
- 简单延迟补偿预留接口（先不做完整预测）  
- Sandbox：双端进同场景、看到对方移动  

### M10+：做游戏向增强

- Lua 脚本、动画、UI 系统、更多渲染特性  
- 编辑器分进程、资源导入管线  
- Dedicated Server target（可选）  

---

## 8. MVP 与「完整引擎」的关系

| | MVP（M0–M4） | 完整可用（约 M9） |
|--|-------------|------------------|
| 目标 | 证明架构与编辑闭环 | 能开做自研游戏原型 |
| 渲染 | ✓ | ✓ 增强 |
| 音频 | — | ✓ |
| 碰撞 | — | ✓ |
| 物理 | — | ✓ |
| AI | — | ✓ |
| 网络 | — | ✓（主机权威即可） |

**明确长期可做但不抢主路径**

- 布料、载具专用物理、帧同步格斗、完整 Client Prediction  
- ML / LLM  
- 可视化蓝图、地形系统、海量开世界流式  

---

## 9. 路线图总表

| 阶段 | 目标 | 预估 |
|------|------|------|
| M0 脚手架 | 三 target 编译，窗口清屏 | 1–2 周 |
| M1 渲染 | Mesh + 纹理 + 相机 | 2–4 周 |
| M2 场景 | ECS + 序列化 | 2–3 周 |
| M3 编辑器 | Hierarchy / Inspector / Viewport | 3–5 周 |
| M4 跨平台 | Mac + Win Sandbox | 1–2 周 |
| M5 Audio | 2D/3D 播放 | 1–2 周 |
| M6 Collision | 查询 + Trigger | 2–4 周 |
| M7 Physics | 刚体接入 | 2–4 周 |
| M8 AI | 寻路 + BT/FSM | 3–5 周 |
| M9 Network | 会话 + 状态复制 | 4–8 周 |
| M10+ | 脚本 / 动画 / 打磨 | 持续 |

并行建议：M5（Audio）可与 M6 部分重叠；**Network 不要早于场景序列化与 Transform 稳定**。

---

## 10. 跨平台约定

1. CMake Presets；CI 编 `engine` + `editor` + `runtime`  
2. 路径统一 `platform::FileSystem`  
3. 着色器：Vulkan GLSL → SPIR-V；Mac 走 MoltenVK  
4. Apple Silicon：第三方 **arm64**  
5. 网络字节序与序列化格式显式约定（Little-Endian + version）  
6. 音频资源格式起步：WAV / OGG  

---

## 11. 代码与设计原则

1. **单一职责**：一模块一类问题  
2. **依赖抽象**：游戏与 scene 依赖 `IPhysicsWorld` 等接口，不绑死 Jolt/ENet 头文件  
3. **无环依赖**：子系统之间只经组件 / 事件通信  
4. **错误处理**：可恢复 → 错误码/Result；致命 → 断言 + 日志；网络错误不当成逻辑成功  
5. **变化频率**：  
   - 高（同步策略、AI 行为资产）→ 数据驱动 + 策略  
   - 中（物理库、音频库）→ 适配器  
   - 低（坐标系、单位：米/秒）→ 硬约定并写进文档  
6. **可观测**：日志 + 各系统 debug draw（碰撞盒、寻路线、网络统计）  

---

## 12. 开发环境（macOS 起点）

| 工具 | 用途 |
|------|------|
| Xcode CLT | Clang / LLDB |
| CMake + Ninja | 构建 |
| CLion 或 Cursor / VS Code | 开发 |
| Vulkan SDK + MoltenVK | 渲染 |
| 各第三方源码 | `third_party/` |

---

## 13. 成功定义

### 第一阶段（约 M4）

- 编辑闭环跑通；Mac + Win 可编译  

### 第二阶段（约 M9，五脏初具）

- Sandbox 同时演示：**看得见、听得见、撞得到、NPC 会追、两台机器能联机晃一晃**  
- 自研小游戏可基于 Bedrock 开坑（平台跳跃 / 小队射击 / 简单生存等）  
- 换物理库或音频库时，游戏层改动面可控（接口稳定）  

---

## 14. 开放决策

| 议题 | 当前倾向 | 备选 |
|------|----------|------|
| 窗口库 | **GLFW 3.4**（已定） | 桌面三端。iOS 以后另写 `platform` 后端，不从 GLFW 长出来 |
| 音频 | miniaudio | FMOD |
| 物理 | Jolt | Bullet / 长期自研 |
| 网络传输 | GameNetworkingSockets | ENet |
| 寻路 | 先路点 + A* | Recast/Detour |
| ECS | 自研精简 | EnTT |
| 脚本 | M10 Lua | 更晚或不做 |
| 第二图形后端 | 暂缓 | Metal / D3D12 |

---

## 修订记录

| 版本 | 日期 | 说明 |
|------|------|------|
| 0.1 | 2026-11-14 | 初稿：命名、架构、渲染向 MVP |
| 0.2 | 2026-11-14 | 扩展为五脏俱全：Audio / Collision / Physics / AI / Network；模块、选型与 M5–M9 路线图 |
| 0.3 | 2026-11-14 | 工具链定为 CMake + Ninja；窗口与输入定为 GLFW 3.4 |
| 0.4 | 2026-12-18 | 明确当前优先：2D 渲染 + 编辑器闭环，新增 `PLAN_2D_EDITOR.md` |
