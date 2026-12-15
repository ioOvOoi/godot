# 调试运动矢量时也解析 MSAA 速度附件

## 问题与触发条件

只开运动矢量调试视图并关闭 TAA 与超分时，速度附件可能已经写入，调试显示却读不到解析后的结果。

## 原理与决定

把 using_debug_mvs 纳入 resolve_velocity_buffer 的条件。保留 has_velocity_buffer(true) 判断，只有存在多采样速度附件才触发解析。

```mermaid
flowchart TD
    N0["保留 · MSAA 速度附件"]:::k
    N1["修改 · RenderForwardClustered · resolve_velocity_buffer"]:::m
    N2["保留 · 运动矢量调试视图"]:::k
    N0 -->|提供多采样输入| N1
    N1 -->|解析供单采样读取| N2
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

调试模式多一次必要的解析。移除该条件会重新漏掉仅有调试视图的情况。回退时保留其他速度消费者。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 RenderForwardClustered、_render_scene，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp](../../servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　开启 MSAA，关闭 TAA 与超分，移动相机并切到运动矢量视图。比较关闭 MSAA 后的方向和覆盖范围。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 DebugMotionMsaa。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · render_forward_clustered.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp)。对照官方条件确认缺少的消费者，不能据此证明画面已正确。
