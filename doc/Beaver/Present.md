# 只探测上一笔呈现，避免在 90 FPS 下阻塞最新帧

## 问题与触发条件

驱动可能在零超时查询最新呈现时仍然阻塞 CPU。此前 90 FPS 运行接近 60 FPS，单靠缩短主循环等待时间无法消除阻塞。

## 原理与决定

先核对实例扩展、设备特性与表面能力，再给符合条件的交换链提交呈现编号。默认只对上一笔连续成功的提交做零超时探测。VK_TIMEOUT 表示尚未确认，最新一帧也计入深度上界。

```mermaid
flowchart TD
    N0["修改 · RenderingContextDriverVulkan"]:::m
    N1["修改 · RenderingDeviceDriverVulkan"]:::m
    N2["新增 · WaitForPresent2KHR 查询路径"]:::a
    N3["保留 · BeaverPresentDepth"]:::k
    N4["保留 · 基础呈现"]:::k
    N0 -->|提供表面查询入口| N1
    N1 -->|扩展启用且编号有效| N2
    N2 -->|上报未确认深度| N3
    N1 -->|缺能力时继续呈现| N4
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

深度上限为 4，表示估计值。缺能力或交换链失效时不沿用旧编号。回退本提交会失去队列深度观测，保留基础 Vulkan。原补丁已包含等待修复。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 RenderingContextDriverVulkan、RenderingDeviceDriverVulkan，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [drivers/vulkan/rendering_context_driver_vulkan.cpp](../../drivers/vulkan/rendering_context_driver_vulkan.cpp)
- [drivers/vulkan/rendering_context_driver_vulkan.h](../../drivers/vulkan/rendering_context_driver_vulkan.h)
- [drivers/vulkan/rendering_device_driver_vulkan.cpp](../../drivers/vulkan/rendering_device_driver_vulkan.cpp)
- [drivers/vulkan/rendering_device_driver_vulkan.h](../../drivers/vulkan/rendering_device_driver_vulkan.h)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　对照 BEAVER_PRESENT=off 与默认模式，重建窗口并检查新编号。90 FPS 下分别采主线程和 PresentMon 的显示间隔。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 Present。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Vulkan WSI](https://docs.vulkan.org/spec/latest/chapters/VK_KHR_surface/wsi.html)。核对 Khronos Vulkan WSI 的 VK_KHR_present_id2 与 VK_KHR_present_wait2。查询哪一帧属于项目策略，规范不保证桌面合成节奏。
