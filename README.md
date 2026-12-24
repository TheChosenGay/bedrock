# Bedrock（磐石）

跨平台 C++ 游戏引擎与编辑器，目标是**五脏俱全、能撑自研游戏**。

> 取名磐石：核心稳定、可承载玩法与工具。英文名 **Bedrock**。

| 项 | 内容 |
|----|------|
| 项目名 | Bedrock |
| 中文名 | 磐石 |
| 语言 | C++17/20 |
| 平台 | macOS · Windows · Linux |
| 产物 | `engine` · `editor` · `runtime` |
| 子系统 | 渲染 · 音频 · 碰撞/物理 · 网络 · 玩法 AI · 场景/ECS |

完整设计见 [`docs/PROJECT.md`](docs/PROJECT.md)（文档版本 0.3）。

当前优先实施计划见 [`docs/PLAN_2D_EDITOR.md`](docs/PLAN_2D_EDITOR.md)：Scene → 2D 批处理渲染 → 资产管理 → 编辑器 UI 与拖拽。

FBO 与 ImGui 集成原理与实现方案笔记见 [`docs/FBO_AND_IMGUI.md`](docs/FBO_AND_IMGUI.md)。

Hazel 架构参考与子系统协作蓝图见 [`docs/HAZEL_ARCHITECTURE.md`](docs/HAZEL_ARCHITECTURE.md)。
