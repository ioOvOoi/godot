# 让 Windows 的 30、60、90 帧限速对齐绝对截止时间

## 问题与触发条件

每帧相对休眠会把本轮过睡带进下一轮，长帧后又可能连续追帧。玩家即使看到平均帧率达标，也会感觉节奏不稳。

## 原理与决定

在主循环原有等待点把起始微秒、窗口状态和唤醒条件交给 BeaverFramePacer。用纪元加帧序号计算截止点，先粗等再短时自旋。迟到至少半帧时重置基准。

```mermaid
flowchart TD
    N0["修改 · Main · main.cpp"]:::m
    N1["保留 · BeaverFramePacer · Delay"]:::k
    N2["保留 · OS · delay_usec"]:::k
    N3["保留 · OS · add_frame_delay"]:::k
    N0 -->|Windows 配套构建| N1
    N1 -->|粗等待| N2
    N0 -->|其他构建| N3
    N1 -->|不满足条件时沿用| N3
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

末段自旋增加 CPU 占用。非目标档或不满足窗口条件时保留原延时语义。撤销此接入会恢复原限速，不改物理积分。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 Main、iteration，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [main/main.cpp](../../main/main.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　分别设 30、60、90 FPS，注入 180 ms 停顿。比较新旧截止点和实际唤醒时间，另采显示事件判断呈现。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 FramePacer。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · main.cpp](https://github.com/godotengine/godot/blob/4.8-stable/main/main.cpp)。保留 Godot 的帧尾等待位置。对照 [SDL 3.2.10 精确延时](https://github.com/libsdl-org/SDL/blob/release-3.2.10/src/timer/SDL_timer.c)，本模块自行维护绝对时序。
