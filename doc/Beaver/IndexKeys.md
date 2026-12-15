# 让提交钩子正确读取含大小写同名符号的 GitNexus 索引

## 问题与触发条件

全仓索引包含 Append 和 append。PowerShell 默认转换成对象时无法同时保留这两个键，导致刷新成功后仍报错。

## 原理与决定

Refresh.ps1 通过 -AsHashtable 保留大小写不同的键，再核对 lastCommit 和 HEAD。

```mermaid
flowchart TD
    N0["保留 · GitNexus · meta.json"]:::k
    N1["修改 · Refresh.ps1 · ConvertFrom-Json -AsHashtable"]:::m
    N2["保留 · 核对 lastCommit 与 HEAD"]:::k
    N0 -->|保留大小写| N1
    N1 -->|读取提交号| N2
    classDef m fill:#fef3c7,stroke:#a16207,color:#0f172a,stroke-width:2px
    classDef k fill:#e2e8f0,stroke:#475569,color:#0f172a,stroke-width:2px
```

图中状态只针对本次提交。跨仓服务按本仓视角标为保留。

## 取舍与回退

保留原有版本不匹配报错。回退此提交会重新触发同名键问题。并发写锁超时属于独立故障。

## 查证路径

GitNexus 1.6.12 · gitnexus status 报告覆盖 12763 个文件且内容一致。此图依据实际脚本和索引文件，未推断 C++ 调用关系。

对应文件可在本提交直接打开。

- [.pi/skills/fork-commit-map/Refresh.ps1](../../.pi/skills/fork-commit-map/Refresh.ps1)

## 验证边界

同一份引擎 meta.json 默认转换报 Append 与 append 冲突，加上 -AsHashtable 后读回 309af06164，与修复前 HEAD 一致。

## 资料与适用范围

[PowerShell 7 ConvertFrom-Json](https://learn.microsoft.com/powershell/module/microsoft.powershell.utility/convertfrom-json#-ashashtable) 的大小写键行为适用于此处。
