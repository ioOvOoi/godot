# 分离附件容量和有效区域，统一 Forward+、GLSL 与 FSR2 的尺寸

## 问题与触发条件

动态比例变化时反复分配主附件会拖慢渲染。仅放大附件又会让屏幕采样读到未写入的边缘，时间域重投影还可能读错上一帧。

## 原理与决定

RenderSceneBuffersRD 按容量分配，Forward+ 按有效区绘制和分簇。GLSL 先限制采样到有效像素中心，再除以实际纹理尺寸。历史使用上一帧范围。FSR2 按最大输入创建上下文，调度使用当前有效尺寸，秒转毫秒。AMD 成功后标记内置历史失效。

```mermaid
flowchart TD
    N0["修改 · RendererViewport"]:::m
    N1["修改 · RenderSceneBuffersRD"]:::m
    N2["修改 · RenderForwardClustered"]:::m
    N3["修改 · ClusterBuilderRD"]:::m
    N4["新增 · active_region_inc.glsl"]:::a
    N5["修改 · TAA 与屏幕空间效果"]:::m
    N6["修改 · FSR2Context · reset_history"]:::m
    N0 -->|配置输出和内部尺寸| N1
    N1 -->|提供容量与有效区| N2
    N2 -->|按有效尺寸分簇| N3
    N2 -->|按视图调度并处理切换| N6
    N1 -->|提供当前和历史范围| N5
    N5 -->|着色器限制采样| N4
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

容量复用会多占用显存。绘制、取样与上下文必须采用同一尺寸约定，单独回退一端会出现边缘污染或缺少 reset_history 字段。先撤销后续依赖它的效果改动。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 RenderSceneBuffersRD、configure、ClusterBuilderRD、FSR2Context，结果指向下列源码或对应头文件。CALLS 命中 configure → create_texture。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [servers/rendering/renderer_rd/cluster_builder_rd.cpp](../../servers/rendering/renderer_rd/cluster_builder_rd.cpp)
- [servers/rendering/renderer_rd/cluster_builder_rd.h](../../servers/rendering/renderer_rd/cluster_builder_rd.h)
- [servers/rendering/renderer_rd/effects/copy_effects.cpp](../../servers/rendering/renderer_rd/effects/copy_effects.cpp)
- [servers/rendering/renderer_rd/effects/copy_effects.h](../../servers/rendering/renderer_rd/effects/copy_effects.h)
- [servers/rendering/renderer_rd/effects/fsr2.cpp](../../servers/rendering/renderer_rd/effects/fsr2.cpp)
- [servers/rendering/renderer_rd/effects/fsr2.h](../../servers/rendering/renderer_rd/effects/fsr2.h)
- [servers/rendering/renderer_rd/effects/luminance.cpp](../../servers/rendering/renderer_rd/effects/luminance.cpp)
- [servers/rendering/renderer_rd/effects/ss_effects.cpp](../../servers/rendering/renderer_rd/effects/ss_effects.cpp)
- [servers/rendering/renderer_rd/effects/ss_effects.h](../../servers/rendering/renderer_rd/effects/ss_effects.h)
- [servers/rendering/renderer_rd/effects/taa.cpp](../../servers/rendering/renderer_rd/effects/taa.cpp)
- [servers/rendering/renderer_rd/effects/taa.h](../../servers/rendering/renderer_rd/effects/taa.h)
- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp)
- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.h](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.h)
- [servers/rendering/renderer_rd/renderer_scene_render_rd.cpp](../../servers/rendering/renderer_rd/renderer_scene_render_rd.cpp)
- [servers/rendering/renderer_rd/shaders/effects/active_region_inc.glsl](../../servers/rendering/renderer_rd/shaders/effects/active_region_inc.glsl)
- [servers/rendering/renderer_rd/shaders/effects/copy.glsl](../../servers/rendering/renderer_rd/shaders/effects/copy.glsl)
- [servers/rendering/renderer_rd/shaders/effects/luminance_reduce.glsl](../../servers/rendering/renderer_rd/shaders/effects/luminance_reduce.glsl)
- [servers/rendering/renderer_rd/shaders/effects/motion_vectors.glsl](../../servers/rendering/renderer_rd/shaders/effects/motion_vectors.glsl)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_contact_shadows.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_contact_shadows.glsl)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_reflection.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_reflection.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ss_effects_downsample.glsl](../../servers/rendering/renderer_rd/shaders/effects/ss_effects_downsample.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssao.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssao.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssil.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssil.glsl)
- [servers/rendering/renderer_rd/shaders/effects/taa_resolve.glsl](../../servers/rendering/renderer_rd/shaders/effects/taa_resolve.glsl)
- [servers/rendering/renderer_rd/shaders/effects/tonemap.glsl](../../servers/rendering/renderer_rd/shaders/effects/tonemap.glsl)
- [servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl](../../servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl)
- [servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.cpp](../../servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.cpp)
- [servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.h](../../servers/rendering/renderer_rd/storage_rd/render_scene_buffers_rd.h)
- [servers/rendering/renderer_viewport.cpp](../../servers/rendering/renderer_viewport.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　固定输出，交替输入奇数尺寸和整尺寸。核对有效边界、历史重置次数、运动矢量尺度和帧时间单位。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 AllocationRegion、ForwardRegion、ReleaseRegion、ScreenUV、UpscaleDispatch。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[FSR 2.2.1](https://github.com/GPUOpen-Effects/FidelityFX-FSR2/blob/v2.2.1/src/ffx-fsr2-api/shaders/ffx_fsr2_common.h)。参考 FSR 2.2.1 的 ClampUv。引擎自行维护前后帧范围。另见 [Godot 4.8 调度入口](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/effects/fsr2.cpp#L498)。
