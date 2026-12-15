---
name: fork-commit-map
description: 在 Godot Fork 或配套渲染模块拆分、审查、提交和标记版本时，用 GitNexus 查证依赖，随每个提交附带可渲染的 Mermaid 变更图和中文技术说明。
---

# 每次提交都让读者看见改动

先读当前仓库的 Git 规则。只在得到相应授权后提交、建标签或推送。只读请求不要更新索引或文件。

1. 先看分支、远端、暂存和工作区。按能解释和回退的功能拆分，接口和首个必需调用同交。重放补丁时保留来源和顺序，不虚构历史。代码注释用中文说清单位、生命周期、边界、线程和回退原因，避免逐行复述。
2. 使用 gitnexus-exploring 和 mermaid。先运行本目录 Refresh.ps1，再用 gitnexus list 核对实际目录。用 gitnexus context 确认入口，用 cypher 或 impact 核对调用者。记录仓库、版本、查询符号、命中文件和缺口。若索引没有反映工作区修改，强制重建并复查。C++ 宏、GLSL、跨仓调用与脚本要逐条回查源码。历史中间版本以该次暂存快照为准，不能把最终关系画到之前。
3. 在 doc/Beaver 下新建独立 Markdown，按功能命名。简述读者可观察的问题、触发条件、根因或需求、原理、选型与代价、改动入口、失败回退、复现命令、实测与未验证项。给出带版本的原始文献链接和适用边界。文档或流程改动写实际工作流，无需编造缺陷。新增架构边界时同步更新总图。
4. 每篇至少一个 fenced mermaid flowchart。节点标注真实符号或文件，边标动词和方向，虚线注明推断或外部依赖。绿色 #dcfce7 表示新增，黄色 #fef3c7 表示修改，红色 #fee2e2 表示删除，紫色 #ede9fe 表示移动，灰色 #e2e8f0 表示保留。用 classDef 和 class 设置深色文字与描边，同时在节点写状态，避免只靠颜色。用本机 Mermaid 渲染并确认生成 SVG。GitHub 渲染 Markdown 文件，git log 显示纯文本。
5. 做最小验证和独立审查。逐文件暂存源码和文章，检查 git diff --cached --check 及完整范围。标题用 type(scope): 具体结果。正文用人话概括问题、原理、方案、取舍、验证、来源和回退，写明图谱文件路径。末尾独立段保留 Why:、Graph:，有真实工单或否决方案才加 Ticket: 或 Rejected:。用 git commit -F 提交，随后核对索引 lastCommit 与 HEAD。失败时先修复索引，不能把提交成功当作图谱已更新。
6. 联合验收后在注释标签中记录各仓完整 SHA、工具链、运行命令、已知限制。保留外部 SDK 和运行库版本。只标记实际验收范围。

首次启用时在仓库根运行 pwsh -NoProfile -File .pi/skills/fork-commit-map/Refresh.ps1 -Install。只安装本仓缺少的 Git 事件钩子。使用其他钩子管理器时由原入口串联 Refresh.ps1。持续编辑时可另开终端运行 gitnexus analyze --watch --skip-skills --skip-agents-md，结束后关闭，避免并发写索引。
