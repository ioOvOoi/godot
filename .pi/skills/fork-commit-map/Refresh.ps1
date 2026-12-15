param([switch]$Install)
$ErrorActionPreference = 'Stop'
$Root = git rev-parse --show-toplevel
if ($LASTEXITCODE) { throw '请从目标仓库执行' }
Push-Location $Root
try {
    if ($Install) {
        $Custom = git config --get core.hooksPath
        if ($Custom) { throw "请从现有钩子目录 $Custom 调用本脚本" }
        $Hooks = git rev-parse --path-format=absolute --git-path hooks
        if ($LASTEXITCODE) { throw '找不到钩子目录' }
        New-Item -ItemType Directory -Force $Hooks | Out-Null
        # Git for Windows 通过 Git 自带的入口 启动 PowerShell。事件参数不参与索引。
        $Runner = '#!/bin/sh' + [char]10 + 'exec pwsh -NoProfile -File "' + ($PSCommandPath.Replace('\','/')) + '"' + [char]10
        foreach ($Event in 'post-commit','post-merge','post-checkout','post-rewrite') {
            $Path = Join-Path $Hooks $Event
            if (Test-Path $Path) {
                if ([IO.File]::ReadAllText($Path) -cne $Runner) { Write-Warning "保留已有钩子 $Path，请手工串联" }
            } else { [IO.File]::WriteAllText($Path,$Runner) }
        }
    }
    # 只做索引，不让 GitNexus 改写项目的提示词和技能。
    gitnexus analyze --skip-agents-md --skip-skills --workers 2
    if ($LASTEXITCODE) { throw 'GitNexus 更新失败，请检查索引日志' }
    $HeadId = git rev-parse HEAD
    # 全仓符号可能同时包含 Append 与 append，必须保留键名大小写才能读取提交号。
    $Meta = [IO.File]::ReadAllText((Join-Path $Root '.gitnexus/meta.json')) | ConvertFrom-Json -AsHashtable
    if (!$HeadId -or $Meta.lastCommit -ne $HeadId) { throw "索引未赶上 $HeadId" }
    Write-Host "GitNexus 已核对 $HeadId"
} finally { Pop-Location }
