# AI 开发指南的来源与协作方式

## 从游戏仓进入引擎

游戏仓 `.pi/settings.json` 从 `Engine/Godot/.pi` 加载四组技能和提示词。在该子模块开发和编译。旧版直接注册 FSR 的试验代码与插件重复，保留在原仓备查。回退工作流时同步还原宿主配置和引擎文档版本。

GitNexus 查证时，`list_repos` 的 `godot` 仍指向旧检出，不能证明子模块文件存在。以 `567965f440` 为基线，用文件比对和配置路径解析验证迁移。此次仅迁移文档，无运行时代码变动。参见 [Git 子模块工作流](https://git-scm.com/docs/gitsubmodules)。

```mermaid
flowchart LR
    A[修改 · 宿主配置] --> B[新增 · 引擎技能与提示词]
    B --> C[保留 · 子模块源码]
    A -.-> D[删除 · 旧软链接入口]
    style A fill:#fef3c7,color:#111
    style B fill:#dcfce7,color:#111
    style C fill:#e5e7eb,color:#111
    style D fill:#fee2e2,color:#111
```

## 致谢与借鉴边界

感谢 [gameknife/gkNextEngine](https://github.com/gameknife/gkNextEngine) 作者 gameknife 与贡献者。它公开了引擎、开发工具和 AI 工作流程，为我们的 Godot Fork 指南提供了具体参考。本项目与其社区的贡献者不因此对本分支的改动承担背书。

参考基线为上游 dev 的 [2c70e0a7](https://github.com/gameknife/gkNextEngine/tree/2c70e0a7f79b9f36ff1d05da1adc12c374e1a576)。上游仓库包含 MIT 许可，见 [LICENSE](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/LICENSE)。本次只学习工作方法，没有复制其 C++、C#、Go 源码、模型提示词正文、素材或工具。Godot 操作说明依本项目 Godot 4.8 接口独立编写。

| 来源 | 学到的机制 | 没照搬的部分 | 本地落点 |
|---|---|---|---|
| [AGENTS.md 的任务验证](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/AGENTS.md#L132) | 说明等待条件、截图能证明什么，以及验证模式的改变 | gnb 命令和 Streamline 专属设置 | [根指南](../../AGENTS.md)与[引擎研发 Skill](../../.pi/skills/engine-godot/SKILL.md) |
| [gnb 的截图入口](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/tools/gnb/internal/validate/validate.go#L181) | 先就绪，在目标阶段取图，检查结果 | 常驻服务、场景规格和退出协议 | [截图 Skill](../../.pi/skills/shot-godot/SKILL.md) |
| [ScadPlay 的现场刷新](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/.agents/skills/scadplay/SKILL.md#L19) | 每轮确认当前视点和“刚才那个”指什么 | 运行中写入并热加载 C#、关卡格式 | [现场 Skill](../../.pi/skills/inspect-godot/SKILL.md) |
| [NextDayz 的验证分层](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/.agents/skills/nextdayz-geomap/SKILL.md#L128) | 预览、数据检查和试玩回答不同问题 | 地图数据、配方和生成工具 | [输入 Skill](../../.pi/skills/input-godot/SKILL.md) |
| [交互验证](https://github.com/gameknife/gkNextEngine/blob/2c70e0a7/AGENTS.md#L166) | 输入、状态与画面分开，失败时保存步骤和现场 | 步骤格式、控制端点和独立验收工具 | [输入 Skill](../../.pi/skills/input-godot/SKILL.md) |

## Godot 侧的接口依据

- [Viewport](https://docs.godotengine.org/en/4.8/classes/class_viewport.html) 的 get_texture 示例说明为什么取图前等 RenderingServer.frame_post_draw，以及获取的是哪个视口。本地文件为 doc/classes/Viewport.xml。它不提供启动、就绪、截图、退出的完整命令。
- [Input](https://docs.godotengine.org/en/4.8/classes/class_input.html) 区分 parse_input_event、action_press 和 _input 回调。实现见 core/input/input.cpp 的 Input::parse_input_event。测试仍需记录状态和处理失败。
- scene/main/node.cpp 的 Node::get_tree_string_pretty 只输出节点层级，不含业务状态。main/main.cpp 提供 --path、--scene、--quit-after 等选项。--quit-after 是迭代次数，不是画面稳定的承诺。

本次核对的本机编辑器版本为 4.8.stable.custom_build.309af0616，与当前 dev 源码版本一致。这里的接口依据不等于具体项目的截图、输入或性能验收已经通过。

## 从提问到决定下一步

~~~mermaid
flowchart TD
    Q["提出一个可观察的问题"] --> R{"缺哪份证据"}
    R -->|"引擎该改哪"| E["godot-engine: 核对接口与版本"]
    R -->|"画面或材质不同"| S["godot-shot: 找真实视口"]
    R -->|"不知道指哪个对象"| I["godot-inspect: 查节点与状态归属"]
    R -->|"按下或松开没生效"| N["godot-input: 复现输入序列"]
    E --> P{"复用现有入口能证明吗"}
    P -->|"能"| V["保存运行条件与证据"]
    P -->|"缺少明确能力"| D["最小复现并确认归属层"]
    S --> V
    I --> V
    N --> P
    D -.->|"单列实现授权"| W["限定范围改动与验证"]
    W -.-> V
    V --> O["汇报观察、结论边界和未验证项"]
    I -.->|"缺少运行现场"| O
    classDef start fill:#dcfce7,stroke:#166534,color:#052e16
    classDef gate fill:#fef3c7,stroke:#92400e,color:#451a03
    classDef route fill:#e0f2fe,stroke:#075985,color:#082f49
    classDef result fill:#ede9fe,stroke:#5b21b6,color:#2e1065
    class Q start
    class R,P gate
    class E,S,I,N,D route
    class V,W,O result
~~~

说明：入口选择由根 AGENTS.md 的路由表承担。箭头指向下一步，虚线标出尚未实现或可能不存在的环节。这是操作指引，不是已安装的自动运行时组件；没有就绪证据或运行连接时，只报告可观察到的范围。

## 组合任务怎么做

- “改完材质给我看看”。先确认修改目标与影响范围。只改当前实例时检查资源共享关系。运行同一镜头，取图后打开文件，说明变化在哪个区域。只有编译日志时不能声称已看见变化。
- “镜头前面那个箱子挪近一点”。先查当前视口和命中对象，区分运行时移动与保存到场景。沿用项目已有编辑方式。不能凭一张旧图直接改共享场景源文件。
- “按下后没有高亮”。先确定事件有没有到达，再看业务状态。如果状态正确才查可见性和渲染。避免同时改输入映射、材质和界面，导致无法判断原因。
- “参考别的引擎实现一下”。先把参考项目解决的问题写成一个可复现的 Godot 场景。检查现有 API 和工具能覆盖多少。仅在缺口明确时讨论引擎层改动，保留原有基础路径。

## 启动前确认版本和项目

在引擎仓库根目录执行以下 PowerShell 命令。先查本机构建产物，若文件名不同，使用实际存在的目标。版本、构建类型和运行路径要一起记录。

~~~powershell
Get-ChildItem .\bin -Filter '*console.exe'
$Godot = (Resolve-Path '.\bin\godot.windows.editor.x86_64.console.exe').Path
& $Godot --version
& $Godot --help | Select-String 'scene|quit-after|log-file|check-only|rendering-method'
~~~

启动场景时先将 $Project 设为含 project.godot 的实际目录，$Scene 设为项目内确认存在的 res:// 路径。以下命令会运行项目，仅在任务需要运行时使用。

~~~powershell
& $Godot --path $Project --scene $Scene
~~~

- 只查脚本解析时，确认该构建支持 --check-only 与 --script。解析通过不代表场景可运行。
- --quit-after 按迭代次数退出，不能作为资源就绪信号。--fixed-fps 改变运行节奏，不用于证明真实呈现性能。无头环境的脚本检查无法替代目标 GPU 的实际画面。
- Godot 的 --scene 只负责选择场景。这些提示词不会自动安装截图、远程查询和回放服务。先找项目现有能力，缺失时报告具体缺口。不可调用参考项目的 gnb 命令来操作本引擎。

## 改动与验收范围

文档和提示词改动检查引用、示例和模板加载。场景问题先运行最小相关场景。C++ 或着色器改动先核对实际构建选项和消费者，选择能复现问题的目标。不要同时在一个输出目录启动互相覆盖的构建。

区分用户要求的操作与排查手段。只读调查保留现场。开发工具默认按需运行，避免把测试入口带进发布包。跨仓工作记录各自路径、版本和实际变更。游戏玩法由游戏项目拥有，通用的引擎能力留在这里。

汇报从可观察的结果开始。给出复现命令、场景和入口、关键证据路径、失败条件、仍未验证的范围。诊断构建若禁用某项功能，不能用该次结果证明正常构建中这项功能已经生效。

## 使用和验证方式

项目级提示词位于 .pi/prompts，指南位于 .pi/skills。Pi 直接加载二者，不需要全局安装。四个命令分别覆盖引擎问题、画面、现场和输入，不绑定某个游戏。其他助手经根指南的表进入，读同一份指南。变量由调用时的场景、项目和路径提供，不预装运行脚本。

~~~powershell
$Godot = (Resolve-Path '.\bin\godot.windows.editor.x86_64.console.exe').Path
& $Godot --version
Get-ChildItem .pi\prompts\godot-*.md -Name
~~~

本次核对模板发现、Skill 发现及带引号参数展开。没有运行游戏或声称截图、查询、回放能力已接入。实施时先有最小测试场景和可复查记录，再决定是否补工具。后续功能见本地 .scratch/ai-friendly-godot/spec.md，该文件不随本次指南提交。新增截图或控制入口时单列实现、实测和回退证据。
