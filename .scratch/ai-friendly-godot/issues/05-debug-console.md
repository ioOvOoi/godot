Status: ready-for-agent

# 控制台与调试测试页

[需求规格](../spec.md)

先在最小开发场景验证 [Limbo Console v0.9.0](https://github.com/limbonaut/limbo_console/tree/v0.9.0) 的 MIT 许可、4.8 兼容和发布排除。备选 [GDShell 1.0-dev2](https://github.com/Kubulambula/Godot-GDShell/tree/1.0-dev2)。复用命令注册和补全。编辑器用 EditorDebuggerPlugin 与 EngineDebugger 调试消息接入同一组操作，游戏项目注册业务命令。无全局热键。

## 验收

游戏聚焦时数字 1 左侧键开关控制台，测试带 Shift、改键、中文输入、Esc、暂停、鼠标捕获恢复和输入不穿透。编辑器一键开启调试页，显示全部已注册功能、说明、参数、当前值、可用性、执行结果与最近错误。提供全部开启、全部关闭、恢复原值、运行测试和停止。全部开启只作用于可恢复的显示项，明确列出互斥、高开销及会改变游戏状态的操作，单独运行。

首批建议命令为 help、status、debug.all、debug.reset、test.run、test.stop。随 01–03 加入 shot、inspect、input.replay。用同一场景对照页面与命令结果，覆盖未知命令、参数错误、断连重连、重复开关和失败现场。未接入的命令显示原因。每次功能变更同步维护帮助和用例。发布包验证无调试入口。

## Comments
