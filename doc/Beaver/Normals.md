# 把法线粗糙度与逐级反射采样限制在有效像素内

## 问题与触发条件

当纹理容量大于视口时，按整张纹理解释屏幕 UV 会把法线和粗糙度读到错误位置。奇数尺寸下，不同反射层级共用坐标还会混入旧像素。

## 原理与决定

ShaderCompiler 为对应纹理读取生成 normal_roughness_uv。Forward+ 按半纹素边界限制采样，sample_ssr_level 分别处理相邻层级，最后按小数 LOD 混合。

```mermaid
flowchart TD
    N0["修改 · ShaderCompiler"]:::m
    N1["新增 · normal_roughness_uv"]:::a
    N2["修改 · scene_forward_clustered.glsl"]:::m
    N3["新增 · sample_ssr_level"]:::a
    N0 -->|生成调用| N1
    N2 -->|定义坐标修正| N1
    N2 -->|分级读取反射| N3
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

编译器生成的调用与 GLSL 定义配套回退。该变更针对 Forward+ 指定纹理，不能扩展到所有材质 UV。

## 查证路径

GitNexus 1.6.12 · BeaverScope 覆盖本轮 45 个文件与 11 个入口头文件。按 name 检索 ShaderCompiler、RenderForwardClustered，结果指向下列源码或对应头文件。图中调用和数据流经本次补丁快照复核，跨仓边与 GLSL 以源码为准。

对应文件可在本提交直接打开。

- [servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl](../../servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl)
- [servers/rendering/shader_compiler.cpp](../../servers/rendering/shader_compiler.cpp)

## 验证边界

按 Build.ps1 的 Windows 配置编译 Editor、Template Debug 与 Template Release，三者成功。使用 bin 下的控制台编辑器运行 --path A:\Workspace\BeaverRenovators --rendering-driver vulkan --quit-after 120 -- --drs --fsr4，退出码 0，RX 9070 XT 创建 FSR 4.1.2。结果属于整组合并源码，未单独编译历史中间状态。

专项复查方法（未在本次重跑全部专项）　用已知方向和粗糙度的图案对照原生与缩放视口，在右下边缘检查是否受到容量外旧数据影响。

## 资料与适用范围

补丁来源为 BeaverRenderPipeline/Patches 下的 ZNormal。基线为 Godot 4.8-stable 6b1d9928da。配套模块 25022ad9aee3dacf644e672824908a5a6e819dff。

[Godot 4.8-stable · shader_compiler.cpp](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/shader_compiler.cpp)。以官方材质生成入口定位采样表达式。额外的坐标变换只适用于本 Fork 的有效区域。
