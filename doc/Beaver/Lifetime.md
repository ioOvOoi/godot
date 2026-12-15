# 分开记录纹理申请、逻辑释放和驱动销毁

## 问题与触发条件

释放 RID 后，GPU 仍可能使用纹理。只看释放请求会低估显存占用，也无法解释延迟回收时的帧等待。

## 原理与决定

RenderingDevice 在创建时读取驱动分配字节数，在逻辑释放与实际销毁处分别报帧号。启用统计时才额外计量等待耗时。

```mermaid
flowchart TD
    N0["修改 · RenderingDevice"]:::m
    N1["保留 · 驱动纹理"]:::k
    N2["保留 · BeaverResourceMetrics"]:::k
    N3["保留 · 延迟销毁队列"]:::k
    N0 -->|读取实际分配量| N1
    N0 -->|Allocated 与 Released| N2
    N0 -->|延迟释放| N3
    N3 -->|销毁时报告 Destroyed| N2
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

复用原有内存计数，统计不决定销毁时机。回退要恢复原有 texture_memory.add，不能连同内存计账一起删除。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 RenderingDevice，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [servers/rendering/rendering_device.cpp](../../servers/rendering/rendering_device.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　在启用统计时创建并释放渲染目标，等队列排空后按驱动 ID 比对分配和销毁。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 ResourceLifetime。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · rendering_device.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/rendering_device.cpp)。以 4.8 的延迟释放队列为依据。统计覆盖被追踪纹理，不能代表整卡显存。
