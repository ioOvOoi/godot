# 半分辨率全局光照双边升采样与阴影并行计算窗口

## 问题与触发条件

在关闭多重采样抗锯齿（启用时间抗锯齿或 FSR 3.1）并开启 `rendering/global_illumination/gi/use_half_resolution` 时，Forward+ 不透明着色器原本对半分辨率 `rbgi/ambient` 与 `rbgi/reflection` 直接做单次双线性采样。前景物体与天空或远景背景交界处的 `2x2` 半分辨率邻域会混入零置信度（`alpha = 0`）或跨深度断层的纹素，使树干轮廓被拉黑至约四分之一亮度，形成可见黑圈。

同时，启用 `provides_gi_buffers` 的 `PRE_OPAQUE` 合成效果原本在 `_render_scene` 进入 `_pre_opaque_render` 之前串行执行，错过了 `_pre_opaque_render` 内为内置全局光照预留的方向光与聚光灯纯深度阴影光栅并行窗口。

## 原理与选型取舍

1. **半分辨率 `2x2` 深度与法线联合双边升采样**：复用 `SceneState::UBO` 与 `ImplementationData` 既有的 `std140` 填充字段 `pad1` 传递 `gi_half_size`，保持 16 字节对齐与缓冲总大小不变。当视口未启用 MSAA、已完成深度预处理且 `rbgi->using_half_size_gi` 为真时，在 `_pre_opaque_render` 结束后将当帧预处理深度复制到 `RB_TEX_BACK_DEPTH`（`set = 1, binding = 24`）。`scene_forward_clustered.glsl` 按 `hp * 2` 定位与 `gi.glsl`（`sc_half_res`）一致的全分辨率代表像素，跳过反向 Z 天空纹素（`raw_d <= 0.0`），联合双线性权重、法线夹角高次项（16 次幂）与相对观察深度指数衰减计算几何权重 `wg`。漫反射与反射的 RGB 按 `wg * alpha` 归一化，混合置信度 `alpha` 按 `wg` 归一化，避免零覆盖邻居压暗有效前景；四个邻居均被几何拒绝时回退双线性采样。全分辨率模式与 MSAA 模式保持原路径。
2. **同图阴影光栅与外部全局光照并行窗口**：不改写 `RenderingDevice` 为多 `VkQueue` 异步队列，避免绕过 `RenderingDeviceGraph` 单主队列资源状态追踪引发竞态或设备故障。在 `_render_scene` 提前调用 `gi.allocate_gi_buffers(rb)` 后，普通 `PRE_OPAQUE` 合成效果保持原位置运行；声明 `COMPOSITOR_EFFECT_FLAG_PROVIDES_GI_BUFFERS` 的效果通过 `_process_compositor_effects` 新增的 `p_only_gi_providers` 过滤参数移入 `_pre_opaque_render` 的 `_render_shadow_process()` 与 `_render_shadow_end()` 之间，由 `RenderingDeviceGraph` 将其计算着色器或光线查询与纯深度阴影光栅化并列排程。

```mermaid
flowchart TD
    R["修改 · RenderForwardClustered::_render_scene"]:::mod
    A["保留 · GI::allocate_gi_buffers"]:::keep
    E0["修改 · _process_compositor_effects · 普通 PRE_OPAQUE"]:::mod
    P["修改 · RenderForwardClustered::_pre_opaque_render"]:::mod
    SB["保留 · _render_shadow_begin / _render_shadow_process"]:::keep
    EG["移动 · _process_compositor_effects · 仅 GI 提供者"]:::move
    GP["保留 · GI::process_gi · SDFGI / VoxelGI"]:::keep
    SE["保留 · _render_shadow_end"]:::keep
    CD["新增调用 · _render_buffers_copy_depth_texture"]:::add
    UBO["修改 · SceneState::UBO / ImplementationData · gi_half_size"]:::mod
    FS["修改 · scene_forward_clustered.glsl · 2x2 双边升采样"]:::mod
    CE["外部 · CompositorEffect::_render_callback"]:::keep

    R -->|提供者启用时预先分配目标| A
    R -->|跳过 GI 提供者| E0
    R -->|传入 ce_provides_gi_buffers| P
    P -->|准备方向光与聚光灯阴影| SB
    SB -->|打开同图并行区间| EG
    SB -->|无外部提供者时运行内置路径| GP
    EG -.->|调度计算与光线查询| CE
    EG -->|汇合至阴影绘制收尾| SE
    GP -->|汇合至阴影绘制收尾| SE
    P -->|半分辨率且非 MSAA 时复制预处理深度| CD
    R -->|写入半分辨率标志| UBO
    CD -->|绑定 depth_buffer 24| FS
    UBO -->|门控双边分支| FS
    CE -.->|写入 rbgi/ambient 与 reflection| FS

    classDef add fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef mod fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef move fill:#ede9fe,stroke:#6d28d9,color:#0f172a,stroke-width:2px
    classDef keep fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。外部合成效果回调按引擎视角标为外部保留。

## 改动入口与失败回退

- [servers/rendering/renderer_rd/renderer_scene_render_rd.h](../../servers/rendering/renderer_rd/renderer_scene_render_rd.h)
- [servers/rendering/renderer_rd/renderer_scene_render_rd.cpp](../../servers/rendering/renderer_rd/renderer_scene_render_rd.cpp)
- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.h](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.h)
- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp)
- [servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered_inc.glsl](../../servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered_inc.glsl)
- [servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl](../../servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl)

SDFGI 启用时仍按既有优先级关闭 `ce_provides_gi_buffers` 并置 `ce_skip_gi_providers = true`，不会重复运行外部提供者。全分辨率全局光照或无外部提供者时不触发额外深度复制与 `2x2` 邻域采样。外部提供者内部若逐阶段插入 `capture_timestamp` 仍会引入图级栅栏，须在常态运行中关闭逐阶段时间戳以获得完整并行重叠。代码回退可整体撤销本提交，不改变项目配置文件格式。

## 查证与复现

使用 GitNexus `1.6.12` 在 `Engine/Godot` 索引 `BeaverGodot`（基线 `1330939287`）执行 `context _pre_opaque_render` 与 `context _process_compositor_effects`，并通过 Cypher 查询 `CALLS` 入边核对 `_process_compositor_effects`、`_pre_opaque_render`、`_render_buffers_ensure_depth_texture`、`_render_buffers_copy_depth_texture` 与 `allocate_gi_buffers` 的全部调用方。确认 `RenderForwardMobile::_render_scene` 沿用默认参数 `p_only_gi_providers = false`，行为不变；`SceneState::UBO` 与 `ImplementationData` 的 `std140` 偏移及 `multiview_uv` 多视图宏分支经源码逐行核对，提交后运行 `Refresh.ps1` 同步索引至最新 `HEAD`。

本机编译与副屏无抢焦点验证命令如下：

```powershell
$env:BEAVER_FSR_SDK = 'A:\Workspace\BeaverDevTools\FidelityFX-SDK-2.4.0\FidelityFX'
$Scons = 'A:\Workspace\BeaverDevTools\SCons\Scripts\scons.exe'
$Modules = 'A:\Workspace\BeaverRenovators\Plugins\BeaverRenderPipeline\Modules'
& $Scons platform=windows target=editor "custom_modules=$Modules" d3d12=no accesskit=no -j4
& $Scons platform=windows target=template_debug "custom_modules=$Modules" d3d12=no accesskit=no -j4
& $Scons platform=windows target=template_release "custom_modules=$Modules" d3d12=no accesskit=no -j4
& 'A:\Workspace\BeaverRenovators\Engine\Godot\bin\godot.windows.editor.x86_64.console.exe' --path 'A:\Workspace\BeaverRenovators' --rendering-driver vulkan --position -1000,100 --resolution 960x540 --quit-after 60
```

实测范围覆盖 Windows x86_64 Vulkan Forward+ 下的 Editor、Template Debug 与 Template Release 编译链接、Mermaid 图渲染 SVG 及副屏实机烟雾测试。多视图 XR 头显与插件侧新管线联合连续运镜留归集成阶段联合验收。

## 资料与适用范围

- [Godot 4.8-stable · render_forward_clustered.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp) 与 [gi.glsl](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/shaders/environment/gi.glsl)：沿用 `_pre_opaque_render` 的阴影并行区间与 `sc_half_res` 的 `hp * 2` 半分辨率像素对应关系。
- Wild Ox Studios，[Godot PR #126461](https://github.com/godotengine/godot/pull/126461)（提交 `13d6a9941e`，MIT）：在此前移植的 `provides_gi_buffers` 接口基础上扩展阴影并行调度与半分辨率双边合成。
- Johannes Kopf 等，[Joint Bilateral Upsampling](https://johanneskopf.de/publications/jbu/)（SIGGRAPH 2007），以及寒霜 GIBS（SIGGRAPH 2021 *Global Illumination Based on Surfels*）：采用全分辨率深度与法线引导的低分辨率光照缓冲边缘保持升采样，并对有效覆盖度做分离归一化。仅适用于本 Fork 的 Windows Vulkan Forward+ 路径。
