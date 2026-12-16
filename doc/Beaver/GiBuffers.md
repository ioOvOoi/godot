# 让插件为 Forward+ 不透明材质提供间接光

## 制作者如何使用

在 Windows Vulkan 的 3D 场景中，为 Camera3D 或 WorldEnvironment 的 Compositor 添加实现了 `_render_callback` 的 CompositorEffect。选择 `EFFECT_CALLBACK_TYPE_PRE_OPAQUE`，打开 `provides_gi_buffers`，关闭环境中的 SDFGI。提供者须为每个视图完整写入漫反射与反射两张纹理。把不透明白色粗糙球放在无直射光的暗环境，先写入红色环境光并把反射权重置零，再禁用效果。球应从红色恢复原来的暗色。这个开关默认关闭，单独打开不会生成光照算法。

## 术语与边界

- **GI 提供者** 指在不透明绘制前填充当前视口间接光的合成效果。普通合成效果仍按原时机运行。多个提供者没有自动合并协议，集成时指定一个最终写入者。
- **算法核心** 指可跨引擎复用的计算逻辑和着色算法。其输入输出约定需要明确空间、单位、曝光和时间历史，不引用 Godot 的 RID、节点或回调类型。
- **引擎适配层** 把当前引擎的视图、纹理和执行时序映射到算法。Godot 首选 GDExtension。确实依赖未开放的 C++ 接口时再评估随引擎编译的 External Module。外部模块只解决源码隔离，跨引擎移植还要适配资源、同步和着色语言。

## 决策与分工

1. 此提交只在 Fork 打通原生材质消费入口。若改用最终画面叠色，就无法沿用不透明材质原有的间接光混合。接口沿用已有纹理空间，无新项目设置或图形后端。
2. 后续独立仓库先做一个输出可控常量的 Godot 提供者，固定曝光与相机，采集开关、SDFGI、MSAA 和半分辨率对比帧。确认接口可用后再用算法替代常量。单独验证几何、光源和加速结构需求，此接口没有提供这些数据。
3. 有可复用的计算后再提取独立核心。其他引擎只定义适配边界，待有第二个实际使用方时验证。此提交不包含 PXTGI、HDDAGI、Unreal Engine 或 Unity 集成。

## 资源与回退

`scene/resources/compositor.cpp` 将属性转发至 RenderingServer。Forward+ 深度预处理提供 `forward_clustered/normal_roughness`。在回调中用 `render_data.get_render_scene_buffers()` 取得当帧缓冲，检查 `has_texture("rbgi", "ambient")`。`rbgi/ambient` 和 `rbgi/reflection` 均为 RGBA16F，每视图一层。RGB 为间接光，A 为对应混合权重。按照实际纹理尺寸调度，半分辨率由 `rendering/global_illumination/gi/use_half_resolution` 控制。视口变化后重新获取句柄，避免跨帧持有失效纹理。

SDFGI 启用时跳过提供者回调，其他效果不受此跳过逻辑影响。接管时替代 VoxelGI 的不透明间接光路径。透明面和使用烘焙光图的表面不读这些缓冲，反射探针可能覆盖结果。验证时先移除探针。运行期回退应禁用该效果，代码回退可整体撤销此功能提交。

```mermaid
flowchart LR
    C["修改 · CompositorEffect"] -->|登记提供者标志| R["修改 · RenderForwardClustered::_render_scene"]
    R -->|启用 SDFGI 时保留| S["保留 · GI::process_gi"]
    R -->|提供者接管时准备目标| A["新增 · GI::allocate_gi_buffers"]
    S -->|复用分配逻辑| A
    A -->|创建两张纹理| B["保留 · RenderSceneBuffersRD"]
    R -->|筛选并分发| E["修改 · _process_compositor_effects"]
    E -.->|调用外部实现| P["外部 · _render_callback"]
    P -.->|写入间接光| B
    B -->|供不透明材质采样| F["保留 · scene_forward_clustered.glsl"]
    classDef add fill:#dcfce7,stroke:#15803d,color:#0f172a
    classDef mod fill:#fef3c7,stroke:#a16207,color:#0f172a
    classDef keep fill:#e2e8f0,stroke:#475569,color:#0f172a
    class A add
    class C,R,E mod
    class S,B,F,P keep
```

## 来源与验证边界

移植自 Wild Ox Studios的 [Godot #126461](https://github.com/godotengine/godot/pull/126461)，[审查版本 13d6a9941e](https://github.com/godotengine/godot/commit/13d6a9941efbe15a22b50f0cd5cac55c09299fd4)，沿用 Godot MIT 许可和仓库版权声明。检索 `provides_gi_buffers`、`CompositorEffect` 和 GI 缓冲。上游仍开放。相对 Fork `567965f440`，深度预处理的 `finish_depth` 改用 `using_opaque_gi`，保留 Fork 绘制参数。与上游补丁相比，额外将活动提供者计入 `force_depth_pre_pass`。关闭 `rendering/driver/depth_prepass/enable` 且无其他强制预处理效果时，仍须生成当帧法线与粗糙度。复验时关掉 SSAO、SSR、SSIL 和接触阴影，切换此设置后重启，重复白球测试。内置 GI 的计算开关仍只依赖内置实现，避免覆盖插件输出。后续跟进上游时核对 `COMPOSITOR_EFFECT_FLAG_PROVIDES_GI_BUFFERS` 的位值 32 和绑定。

## 查证与复现

GitNexus 的 `context _process_compositor_effects` 在 `Engine/Godot` 的 `b8c9d21e06` 命中 `servers/rendering/renderer_rd/renderer_scene_render_rd.cpp` 及对应头文件。该版本与基线的 `servers` 和 `scene` 无差异。Cypher 查询入边命中 `forward_clustered/render_forward_clustered.cpp` 和 Mobile 的 `_render_scene`。这项查询无法证明回调次序。按移植后的 `_render_scene` 源码核对，提供者在 `_process_compositor_effects` 之前取得分配好的缓冲，Mobile 沿用默认参数。新工作树初次索引未完成，以上调用关系由基线索引与源码交叉确认。

在 Windows 的引擎仓库根目录，使用 Visual Studio 14.5 和 Windows SDK 10.0.26100.0 运行以下命令。五个 C++ 编译单元均已通过。两个 Mermaid 图用 Mermaid CLI 12.2.0 生成 SVG。完整编辑器链接、导出模板、插件实际回调、画面和性能尚未验证。

```powershell
$Objects = 'scene/resources/compositor', 'servers/rendering/rendering_server', 'servers/rendering/renderer_rd/environment/gi', 'servers/rendering/renderer_rd/renderer_scene_render_rd', 'servers/rendering/renderer_rd/forward_clustered/render_forward_clustered' | ForEach-Object { "bin/obj/$_.windows.editor.x86_64.obj" }
uvx --with zstandard scons platform=windows target=editor accesskit=no debug_symbols=no optimize=none d3d12=no vulkan=yes opengl3=no -j4 @Objects
```
