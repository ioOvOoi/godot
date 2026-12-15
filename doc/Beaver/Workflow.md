# 让每次引擎提交都能从中文说明追到代码图和索引版本

## 问题与触发条件

提交标题无法说明为什么把几个接口放在一起，也看不到哪些依赖来自外部模块。索引停在旧提交时，读者容易把已删除的调用当成现状。

## 原理与决定

AGENTS.md 引导维护者先用 GitNexus 找入口，再在源码和暂存快照中复核关系。每次提交附上独立的 Mermaid 文件内图，节点同时写明状态和颜色。Refresh.ps1 在本地 Git 事件后更新索引，并将 lastCommit 与 HEAD 比较。

```mermaid
flowchart TD
    N0["新增 · AGENTS.md"]:::a
    N1["新增 · fork-commit-map · SKILL.md"]:::a
    N2["保留 · GitNexus · cypher"]:::k
    N3["新增 · 每次变更的 Markdown 与 Mermaid"]:::a
    N4["保留 · Git 提交"]:::k
    N5["新增 · Refresh.ps1"]:::a
    N6["保留 · GitNexus · analyze"]:::k
    N0 -->|指定审查流程| N1
    N1 -->|查符号和依赖| N2
    N2 -->|源码复核后绘图| N3
    N3 -->|与实现共同暂存| N4
    N4 -->|安装后触发 post-commit| N5
    N5 -->|检查提交号| N6
    classDef a fill:#dcfce7,stroke:#15803d,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

Git 日志只显示文字与路径，请从对应提交浏览 Markdown。同步刷新可能拖慢 Git 命令，失败不会撤销提交。重装时保留已有钩子。撤销本流程前，仅移除本脚本安装且内容未变的四个入口，再回退文档和脚本。

## 查证路径

GitNexus 1.6.12 · 配套模块索引查询 BeaverFsr 等类。BeaverScope 的 CALLS 查询核对 configure → create_texture。工作流事件由 Git 实测，未推断成引擎内部调用。

对应文件可在本提交直接打开。

- [AGENTS.md](../../AGENTS.md)
- [.pi/skills/fork-commit-map/SKILL.md](../../.pi/skills/fork-commit-map/SKILL.md)
- [.pi/skills/fork-commit-map/Refresh.ps1](../../.pi/skills/fork-commit-map/Refresh.ps1)

## 验证边界

配套模块仓库执行 git hook run post-commit 成功。真实提交 25022ad9 后刷新回报完整提交号。八张引擎功能图用 Mermaid 11.17.0 在 Edge 无头渲染成功。未在 GitHub 线上预览。

在本机 Fork 根目录运行 pwsh -NoProfile -File .pi/skills/fork-commit-map/Refresh.ps1 -Install。对配套仓库，从其根目录调用同一个脚本的绝对路径。安装范围仅本地，路径改变后核对原入口。

## 资料与适用范围

[Git 2.53 钩子](https://git-scm.com/docs/githooks/2.53.0)规定本地事件语义。[GitHub Mermaid 文档](https://docs.github.com/en/get-started/writing-on-github/working-with-advanced-formatting/creating-diagrams)说明 Markdown 渲染位置。GitNexus 1.6.12 的 analyze 与 cypher 以本机帮助为准。
