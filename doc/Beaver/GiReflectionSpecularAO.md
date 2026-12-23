# 已遮挡 GI 反射缓冲的物理高光微遮挡

## 问题与触发条件

当外部全局光照提供者（如 SurfaceGI）输出已包含几何光线遮挡的 `rbgi/reflection` 缓冲，并且场景中存在暗室反射明亮门窗的非金属低粗糙度表面时，Forward+ 不透明材质原本仍对 `indirect_specular_light` 乘以基于漫反射环境光亮度推导的启发式遮挡因子 `specular_occlusion`。该公式计算 `luminance(ambient_light) * 2.0 * 4.0`，在暗室低漫反射亮度下会把已经过几何遮挡验证的镜面反射额外压暗约 80%，造成门窗倒影失真与暗角。

## 原理与选型取舍

1. **跟踪 GI 反射覆盖置信度**：在 `scene_forward_clustered.glsl` 的 `fragment_shader` 中声明 `gi_reflection_confidence`（初值 `0.0`）。在 `!USE_LIGHTMAP` 分支混入 `buffer_reflection` 后，记录 `clamp(buffer_reflection.a, 0.0, 1.0)`。随后在聚簇反射探针合成后，若 `reflection_accum.a > 0.0`（局部反射探针覆盖了间接高光），按 `1.0 - clamp(reflection_accum.a, 0.0, 1.0)` 衰减 `gi_reflection_confidence`，确保启发式遮挡仅在未由外部 GI 反射缓冲覆盖的部分生效。
2. **寒霜 Lagarde 物理微遮挡**：对未启用 `BENT_NORMAL_MAP_USED` 且未禁用 `SPECULAR_OCCLUSION_DISABLED` 的分支，保留原启发式 `specular_occlusion` 作为天空与探针回退。同时按 Lagarde & de Rousiers（Frostbite SIGGRAPH 2014）计算物理高光微遮挡 `lagarde_so = clamp(pow(clamp(dot(normal, view), 0.0001, 1.0) + ao, exp2(-16.0 * roughness - 1.0)) - 1.0 + ao, 0.0, 1.0)`，并通过 `mix(specular_occlusion, lagarde_so, gi_reflection_confidence)` 加权混合。光滑表面在有 AO 时保留物理镜面反射，粗糙表面随 `ao` 平滑衰减，避免对已遮挡 `rbgi/reflection` 二次误杀。
3. **最小改动范围**：不修改 `SceneState::UBO`、不新增描述符绑定、不改动 `BENT_NORMAL_MAP_USED` 锥交集分支与 `USE_LIGHTMAP` 路径，仅在单个 Forward+ 主片元着色器中增加 6 行逻辑。

```mermaid
flowchart TD
    Init["新增 · gi_reflection_confidence = 0.0"]:::add
    MixGI["修改 · 混入 buffer_reflection 并记录置信度"]:::mod
    Probe["修改 · 聚簇反射探针覆盖时按 1-a 衰减置信度"]:::mod
    OldSO["保留 · 启发式 specular_occlusion · ambient_light 亮度"]:::keep
    NewSO["新增 · Lagarde computeSpecularAO · ndotv/ao/roughness"]:::add
    Blend["修改 · mix(specular_occlusion, lagarde_so, gi_reflection_confidence)"]:::mod
    Out["保留 · indirect_specular_light 输出"]:::keep
    Ext["外部 · rbgi/reflection · SurfaceGI 写入"]:::keep

    Init --> MixGI
    Ext -.->|提供已遮挡反射与 alpha| MixGI
    MixGI --> Probe
    Probe --> Blend
    OldSO --> Blend
    NewSO --> Blend
    Blend --> Out

    classDef add fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef mod fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef keep fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。外部 GI 提供者按引擎视角标为外部保留。

## 改动入口与失败回退

- [servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl](../../servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl)：第 1828 行声明 `gi_reflection_confidence`，第 2164 行记录 `buffer_reflection.a`，第 2260 行按 `reflection_accum.a` 衰减，第 2332-2335 行以 `lagarde_so` 按置信度混合。

当 `buffer_reflection.a == 0`（天空或未覆盖区域）时，`gi_reflection_confidence` 为 `0.0`，完全退回既有启发式 `specular_occlusion`。当局部反射探针 `reflection_accum.a == 1.0` 时同样退回既有路径。回退本提交只需 `git revert` 该提交，无数据结构或配置格式变更。

## 查证与复现

在 `Engine/Godot` 仓库（分支 `feat/gi-halfres-shadow-parallel`，基线 `2bdfc1f50089449b6b0e8f3e7116923e1c17912d`）核对 GitNexus `1.6.12` 索引状态（`lastCommit` 匹配基线）。因 `scene_forward_clustered.glsl` 属 GLSL 着色器源码，直接逐行核对 `fragment_shader` 中 `buffer_reflection`、`reflection_accum`、`ambient_light`、`indirect_specular_light`、`specular_occlusion` 及 `BENT_NORMAL_MAP_USED` / `SPECULAR_OCCLUSION_DISABLED` / `USE_LIGHTMAP` 宏分支，确认无符号冲突与跨视图问题。

```powershell
git -C Engine/Godot diff -- servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl
```

本次提交仅修改 GLSL 着色器逻辑，不涉及 C++ 头文件与绑定变更。

## 资料与适用范围

- Sébastien Lagarde 与 Charles de Rousiers，[Moving Frostbite to Physically Based Rendering 3.0](https://seblagarde.wordpress.com/wp-content/uploads/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf)（SIGGRAPH 2014，第 4.10.2 节 `computeSpecularOcclusion`）：给出基于 `NdotV`、`AO` 与 `roughness` 的经验物理微遮挡公式。
- [Godot 4.8-stable · scene_forward_clustered.glsl](https://github.com/godotengine/godot/blob/4.8-stable/servers/rendering/renderer_rd/shaders/forward_clustered/scene_forward_clustered.glsl)：沿用既有 `!USE_LIGHTMAP`、`!SPECULAR_OCCLUSION_DISABLED` 与 `!BENT_NORMAL_MAP_USED` 分支结构。仅适用于本 Fork 的 Windows Vulkan Forward+ 路径。
