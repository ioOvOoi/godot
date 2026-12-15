# 在容量内复用环境遮蔽、间接光和反射的临时纹理

## 问题与触发条件

有效尺寸随帧变化时，屏幕空间临时纹理仍反复创建和延迟销毁。深度金字塔的物理 mip 向下取整，而奇数有效尺寸又需要向上取整。

## 原理与决定

SSEffects 按容量保留临时资源。GLSL 按每一级有效范围读写，SSAO 与 SSIL 共用去交错采样。边缘工作线程仍参加归约和屏障，只抑制无效写入。

```mermaid
flowchart TD
    N0["修改 · SSEffects"]:::m
    N1["修改 · SSR 与接触阴影"]:::m
    N2["修改 · SSAO 与 SSIL"]:::m
    N3["新增 · ss_effects_gather_inc.glsl"]:::a
    N4["保留 · active_region_inc.glsl"]:::k
    N0 -->|按容量传递纹理| N1
    N0 -->|复用去交错缓冲| N2
    N2 -->|共用采样边界| N3
    N1 -->|按有效区限制读取| N4
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

用常驻容量换取稳定的创建次数。回退必须一起恢复 C++ 分配与着色器寻址，保留上一提交提供的有效区接口。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 SSEffects、RenderSceneBuffersRD，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [servers/rendering/renderer_rd/effects/ss_effects.cpp](../../servers/rendering/renderer_rd/effects/ss_effects.cpp)
- [servers/rendering/renderer_rd/effects/ss_effects.h](../../servers/rendering/renderer_rd/effects/ss_effects.h)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_contact_shadows.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_contact_shadows.glsl)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_reflection.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_reflection.glsl)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_reflection_filter.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_reflection_filter.glsl)
- [servers/rendering/renderer_rd/shaders/effects/screen_space_reflection_resolve.glsl](../../servers/rendering/renderer_rd/shaders/effects/screen_space_reflection_resolve.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ss_effects_downsample.glsl](../../servers/rendering/renderer_rd/shaders/effects/ss_effects_downsample.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ss_effects_gather_inc.glsl](../../servers/rendering/renderer_rd/shaders/effects/ss_effects_gather_inc.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssao.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssao.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssao_blur.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssao_blur.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssao_importance_map.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssao_importance_map.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssao_interleave.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssao_interleave.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssil.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssil.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssil_blur.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssil_blur.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssil_importance_map.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssil_importance_map.glsl)
- [servers/rendering/renderer_rd/shaders/effects/ssil_interleave.glsl](../../servers/rendering/renderer_rd/shaders/effects/ssil_interleave.glsl)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　同一双视口开 SSAO、SSIL、SSR 和接触阴影，预热后交替奇数输入尺寸。检查纹理创建、释放、边缘和帧时间。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 TempReuse。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · ss_effects.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/effects/ss_effects.cpp)。复用官方按视图组织效果的方式。边界约束与容量复用来自本项目。
