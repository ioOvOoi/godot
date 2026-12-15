# 按视口交接不透明颜色、切镜请求和 AMD 超分历史

## 问题与触发条件

切镜时继续混入旧画面会留下残影。多个视口共享重置标记还可能让反射探针提前消费主视口的请求。

## 原理与决定

在不透明阶段按目标读取 BeaverOpaque 的模式。仅对非反射探针消费 BeaverTemporal 请求，清除对应历史。把 Vulkan 命令缓冲交给 BeaverFsr，失败时走内置 FSR2。视口释放时释放目标上下文。

```mermaid
flowchart TD
    N0["修改 · RendererViewport"]:::m
    N1["修改 · RenderForwardClustered"]:::m
    N2["保留 · BeaverTemporal · BeaverOpaque"]:::k
    N3["新增 · GetVkCommandBuffer"]:::a
    N4["保留 · BeaverFsr"]:::k
    N5["保留 · FSR2Effect"]:::k
    N0 -->|帧开始与释放目标| N4
    N1 -->|按目标读取模式与重置| N2
    N1 -->|请求超分| N4
    N4 -->|取得 Vulkan 句柄| N3
    N1 -->|外部调度失败时回退| N5
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

把命令缓冲访问和消费它的调用一起交付。外部模块属于编译依赖，AMD 运行库可以缺席。回退前先撤销后续依赖这一交接点的有效区改动。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 RendererViewport、RenderForwardClustered、_pre_opaque_render，结果指向下列源码或对应头文件。CALLS 命中 _render_scene → _pre_opaque_render。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [drivers/vulkan/rendering_device_driver_vulkan.h](../../drivers/vulkan/rendering_device_driver_vulkan.h)
- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp)
- [servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.cpp](../../servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.cpp)
- [servers/rendering/renderer_viewport.cpp](../../servers/rendering/renderer_viewport.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　同时开启两个视口，仅对一个触发切镜。核对另一个的历史保留，缺失 DLL 时核对 FSR2 接管。 本轮另实测 LookDev --integration 四阶段，比对结果依次为相同、相同、不同、相同。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 Opaque、Temporal、Fsr、Resources、ResetHistory。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · renderer_viewport.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_viewport.cpp)。保留官方视口生命期。AMD 上下文由配套模块管理，原版不提供此接口。
