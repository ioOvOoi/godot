# 视口如何接入外置时域超分

原先渲染器和编辑器直接依赖插件宏与设置。现在 [temporal_upscaler.h](../../servers/rendering/temporal_upscaler.h) 仅声明静态单提供方和共享参数。场景初始化注册，退出撤销。draw_viewports 在活动视口帧开始时更新速度需求，_configure_3d_render_buffers 临时覆盖模式与抗锯齿。无模块时使用原生配置。Node3DEditorViewport 通过诊断回调查目标，Camera3DPreview 在创建及项目变更时同步比例、模式和 TAA。

```mermaid
flowchart TD
  A["修改 · RendererViewport"] -->|帧开始与目标释放| B["新增 · TemporalUpscaler"]
  C["修改 · RenderForwardClustered"] -->|逐视图提交| B
  C -->|提交失败| D["保留 · FSR2Effect"]
  E["修改 · initialize_godot_fsr_module"] -.->|跨仓注册| B
  B -.->|跨仓调用| F["修改 · BeaverFsr::Upscale"]
  G["删除 · FsrInspector"] -.->|移除档位写入| H["保留 · ProjectSettings"]
  classDef added fill:#dcfce7,stroke:#15803d,color:#0f172a
  classDef changed fill:#fef3c7,stroke:#a16207,color:#0f172a
  classDef kept fill:#e2e8f0,stroke:#475569,color:#0f172a
  classDef removed fill:#fee2e2,stroke:#991b1b,color:#0f172a
  class B added
  class A,C,E,F changed
  class D,H kept
  class G removed
```

## 尺寸与回退

Forward+ 从 get_internal_size() 取得有效输入，按该尺寸将 UV 位移转为像素，抖动也以输入像素传递。输出取 get_target_size()。比例 1.0 执行等尺寸抗锯齿，0.5 使两边各减半，奇数截断且至少一个像素。大于 1.0 沿用引擎降采样路径。动态改变输入不要求逐帧清空历史。切镜传 requested_reset，输出变化由提供方重建上下文。外部提交成功后标记内置历史失效。提交前失败当帧执行内置 FSR2，驱动回调失败当帧无法补绘，后续回退。

## 查证与复验

基线为 Engine/Godot 91eebcf 和 Plugins/GodotFsr ed62570。GitNexus list 只确认 GodotFsr，context Upscale 命中声明与实现，Cypher CALLS 查到旧 initialize_godot_fsr_module → InitializeFsrInspector。新函数指针和跨仓调用按源码复核，本次未刷新索引。参考 [Godot 4.8 模块加载](https://github.com/godotengine/godot/blob/4.8-stable/SConstruct) 和 [AMD SDK 2.4.0](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/releases/tag/v2.4.0)，沿用静态注册和动态输入，未接入交换链。

从宿主运行 `Engine\Godot\bin\godot.windows.editor.x86_64.exe --editor --path .`，使用 Forward+ Vulkan。以双线性和 TAA 开启作为基线，勾选开关，保存重开，核对 3D 视口、相机预览、F5、F6 与导出程序的尺寸、实际版本、切镜和 GPU 捕获。去掉运行库核对回退，取消勾选核对原设置。原生模式若已设为 FSR2，关闭插件后仍执行内置 FSR2。完整回退需配对恢复两仓源码及模板。本轮只读核查，未构建、渲染图谱或运行，人工验收待做。
