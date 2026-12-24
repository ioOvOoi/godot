# 从 Windows 入口追到 Vulkan 呈现并固定配套模块与构建方法

不透明材质的间接光接入见 [Forward+ 全局光缓冲接口](GiBuffers.md)，半分辨率双边升采样与阴影并行调度见 [半分辨率全局光照双边升采样与阴影并行计算窗口](GiHalfResParallel.md)，已遮挡 GI 反射缓冲的物理高光微遮挡见 [已遮挡 GI 反射缓冲的物理高光微遮挡](GiReflectionSpecularAO.md)。

## 问题与触发条件

上一轮的可执行文件来自临时补丁树，版本戳仍是官方基线。仅凭文件名无法判断编辑器是否含有新接口，也容易误用游戏目录下的旧模块。

## 原理与决定

从 Windows 入口依次追踪 Main、场景树、渲染服务、Forward+ 和 Vulkan。下图只画本项目启用的路径，箭头包括调用、注册与数据流。黄色表示相对官方 4.8 有修改，绿色表示本轮新增的开发资料，灰色表示保留或外部依赖。

```mermaid
flowchart TD
    N0["保留 · platform/windows · godot_windows.cpp"]:::k
    N1["修改 · Main · setup / start / iteration"]:::m
    N2["保留 · EditorNode"]:::k
    N3["保留 · MainLoop · SceneTree"]:::k
    N4["保留 · PhysicsServer3D"]:::k
    N5["保留 · RenderingServerDefault"]:::k
    N6["修改 · RendererViewport"]:::m
    N7["保留 · RendererSceneCull"]:::k
    N8["修改 · RenderForwardClustered"]:::m
    N9["修改 · RenderSceneBuffersRD"]:::m
    N10["修改 · SSEffects 与 GLSL"]:::m
    N11["保留 · BeaverRenderPipeline · 外部模块"]:::k
    N12["修改 · RenderingDevice"]:::m
    N13["修改 · RenderingDeviceDriverVulkan"]:::m
    N14["保留 · Windows 交换链"]:::k
    N15["新增 · 开发索引 · 本文"]:::a
    N0 -->|启动与清理| N1
    N1 -->|编辑器模式创建| N2
    N1 -->|物理和空闲处理| N3
    N1 -->|物理步进| N4
    N1 -->|请求绘制| N5
    N5 -->|遍历视口| N6
    N6 -->|提交相机| N7
    N7 -->|经场景渲染接口分发| N8
    N8 -->|访问本视口附件| N9
    N8 -->|不透明绘制前分配间接光目标| GiAllocation["新增 · GI::allocate_gi_buffers"]:::a
    GiAllocation -->|按视图分配| N9
    N8 -->|按标志调用 GI 提供者| GiEffect["修改 · CompositorEffect"]:::m
    N8 -->|屏幕空间效果| N10
    N8 -->|颜色| N11
    N8 -->|提交时域输入| N16["新增 · TemporalUpscaler"]:::a
    N17["保留 · 外置模块"]:::k -.->|注册回调| N16
    N1 -->|模块初始化和帧尾等待| N11
    N9 -->|创建纹理| N12
    N12 -->|执行与呈现| N13
    N13 -->|提交图像| N14
    N15 -->|导航起点| N0
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

构建取同级 BeaverRenderPipeline 的已提交 Modules。源码已经包含补丁，不再执行 patch。要重建旧版，请在两个独立检出分别选择对应提交，并使用原版匹配的运行库。回退单项遵循各篇的依赖顺序。

## 查证路径

GitNexus 1.6.12 · 专项索引 BeaverScope 通过 Cypher 按名核对 Main、MainLoop、SceneTree、EditorNode、RenderingServerDefault、RendererViewport、RenderForwardClustered、RenderingDevice、RenderingDeviceDriverVulkan 等入口。以 _render_scene 和 configure 的 CALLS 辅助定位。平台入口、虚调用、宏与 GLSL 另查源码。此图是模块导航，不逐一列出引擎全部类型。

## 从哪里开始读

1. [Windows 启动](../../platform/windows/godot_windows.cpp) 调用 Main::setup、start 和 cleanup。[平台循环](../../platform/windows/os_windows.cpp) 进入 [Main::iteration](../../main/main.cpp)。编辑器模式创建 [EditorNode](../../editor/editor_node.h)。游戏由 [SceneTree](../../scene/main/scene_tree.h) 处理节点。物理服务器独立步进。
2. [RenderingServerDefault](../../servers/rendering/rendering_server_default.cpp) 直接或经队列执行绘制。[RendererViewport](../../servers/rendering/renderer_viewport.cpp) 遍历视口。[场景剔除](../../servers/rendering/renderer_scene_cull.cpp) 准备可见对象，[RD 合成器](../../servers/rendering/renderer_rd/renderer_compositor_rd.cpp) 在 Forward+ 下选择聚簇渲染实现。
3. [RenderingDevice](../../servers/rendering/rendering_device.cpp) 管理资源和提交，[Vulkan 驱动](../../drivers/vulkan/rendering_device_driver_vulkan.cpp) 负责交换链呈现。外部模块在场景初始化阶段注册。游戏端决定动态比例，Fork 负责执行。目标帧率和物理步长相互独立。

## 逐次查看实现

- [外部时域超分接口与视口配置](TemporalUpscaler.md)

- [31cc9add · 调试运动矢量时也解析 MSAA 速度附件](Velocity.md)
- [dd813f00 · 按视口交接不透明颜色、切镜请求和 AMD 超分历史](Upscale.md)
- [81b78eeb · 分开记录纹理申请、逻辑释放和驱动销毁](Lifetime.md)
- [ba97251f · 分离附件容量和有效区域，统一 Forward+、GLSL 与 FSR2 的尺寸](Region.md)
- [9d475e2e · 让 Windows 的 30、60、90 帧限速对齐绝对截止时间](Pacer.md)
- [2a0a5b76 · 只探测上一笔呈现，避免在 90 FPS 下阻塞最新帧](Present.md)
- [6195c764 · 在容量内复用环境遮蔽、间接光和反射的临时纹理](Reuse.md)
- [94d43903 · 把法线粗糙度与逐级反射采样限制在有效像素内](Normals.md)
- [提交规范、图谱和索引事件](Workflow.md)

## 本机开发与重建

引擎基线为 Godot 4.8-stable 的 6b1d9928da。配套仓库 BeaverRenderPipeline 固定在 25022ad9aee3dacf644e672824908a5a6e819dff，使用其中的 Build.ps1 和 Modules。模块自报版本 0.1.0，识别本次组合请使用提交号。游戏目录 Plugins 下的副本由游戏仓库单独固定，不参与这次编译。

Windows x86_64，MSVC 14.5，Windows SDK 10.0.26100.0，SCons 4.11.1，FidelityFX SDK 2.4.0。以下使用本机开发工具布局。新机器需另备同版工具与 SDK，SDK 路径应直接包含 api/include/ffx_api.h。

```powershell
$env:BEAVER_FSR_SDK='A:\Workspace\BeaverDevTools\FidelityFX-SDK-2.4.0\FidelityFX'
& 'A:\Workspace\BeaverRenderPipeline\Build.ps1' -Engine 'A:\Workspace\godot-ioOvOoi' -Scons 'A:\Workspace\BeaverDevTools\SCons\Scripts\scons.exe' -Jobs 5
```

运行 FSR 3 或 4 时将同版 amd_fidelityfx_loader_vk.dll、amd_fidelityfx_upscaler_vk.dll 和许可声明放在编辑器旁。DLL、SDK 和构建产物不属于源码标签。缺少 DLL 时核对内置 FSR2 回退。

```powershell
& 'A:\Workspace\godot-ioOvOoi\bin\godot.windows.editor.x86_64.exe' --editor --path 'A:\Workspace\BeaverRenovators'
& 'A:\Workspace\godot-ioOvOoi\bin\godot.windows.editor.x86_64.console.exe' --path 'A:\Workspace\BeaverRenovators' -- --drs --fsr4
```

不要从 HostV2 启动编辑器。它是已经导出的游戏。图谱和本次验证只覆盖这套 Windows Forward+ 与 Vulkan 路径，不包含所有平台、所有画质或工单 33、41 的完整验收。

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

## 资料与适用范围

[Godot 4.8 Windows 编译指南](https://docs.godotengine.org/en/4.8/contributing/development/compiling/compiling_for_windows.html)说明 SCons 构建方式。自定义模块及 FidelityFX 版本由本项目单独固定。
