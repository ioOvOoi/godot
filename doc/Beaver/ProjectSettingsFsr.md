# 项目设置里的 FSR 3.1 抗锯齿

## 读者看到的现象

打开 Beaver Renovators，进入项目设置 → 渲染 → 抗锯齿，可直接选择 FSR 3.1 Native AA、Quality、Balanced、Performance。编辑器 3D 视口与运行中的游戏使用同一份设置，重开项目后保持不变。

## 触发条件

项目设置启用 `rendering/anti_aliasing/quality/fsr_3_1`。关闭时沿用 Godot 原有缩放模式，其他项目默认仍是关闭。

## 实现

- [GodotFsr](https://github.com/ioOvOoi/GodotFsr) 注册设置与档位控件，复用项目缩放模式和比例。编辑器与游戏通过原有 FSR 2 时域路径获取抖动、深度和运动矢量。
- 编入模块后，编辑器按开关屏蔽重复抗锯齿并显示视口诊断。Forward+ 入队失败时使用内置 FSR 2。若入队后驱动回调失败，下一帧才回退。
- 未编入模块时，条件编译排除插件调用，保留 Godot 自带缩放路径。

## 为什么这样选

Godot 4.8 已有 FSR2 视口通道、抖动、速度缓冲和历史重置，再加一套并行设置会让保存、回退和导出各写一遍。因此只加一个开关和档位入口。

## 回退

选择 Disabled 恢复原模式与比例；没有 AMD 运行库时渲染端改走内置 FSR 2。项目设置关闭时本功能完全不参与。

## 复现

编辑器打开项目，项目设置 → 渲染 → 抗锯齿 → FSR 3.1 Quality，保存，重开项目确认仍是 Quality。切回 Disabled 确认原 MSAA 设置恢复。

## 来源与查证

引擎子模块以 `d849ab5aed` 为基线。GitNexus 的解析进程超时，没有生成有效提交戳。按源码核对 插件 `FsrInspector.cpp` 的档位写入、`editor/scene/3d/node_3d_editor_viewport.cpp` 的模式选择、`servers/rendering/renderer_viewport.cpp` 的帧开关与 `render_forward_clustered.cpp` 的调度。参见 [Godot 4.8 视口](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_viewport.cpp)。切换开关后，设置版本变化会刷新渲染端缓存。

```mermaid
flowchart LR
  A["新增 · 项目设置 fsr_3_1"]:::added --> B["修改 · viewport 缩放模式 FSR2"]:::modified
  B --> C["修改 · forward_clustered 调度"]:::modified
  C -->|提交请求| D["新增 · 请求 AMD FSR 3.1"]:::added
  C -->|入队失败| E["保留 · 内置 FSR 2"]:::keep
  F["新增 · 3D 视口信息面板"]:::added --> G["新增 · GetFsrDiagnostics"]:::added

  classDef added fill:#dcfce7,stroke:#166534,color:#14532d
  classDef modified fill:#fef3c7,stroke:#92400e,color:#78350f
  classDef keep fill:#e2e8f0,stroke:#475569,color:#1e293b
```

绿色新增，黄色修改，灰色保留。
