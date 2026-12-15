# 渲染管线静态检查

[基线运行](https://github.com/ioOvOoi/godot/actions/runs/49545893737) 在平台构建前失败。按 `.pre-commit-config.yaml` 用 clang-format 23.1.5 分别处理 C++ 和 GLSL，将局部变量拼写统一为 neighbor，并给 Fork 的 `.pi` 目录指定仓库负责人。保留原有检查规则。GitNexus 调用关系沿用渲染管线图，本次仅改局部名称、格式与归属，无函数签名变化。

## 不加载外置模块的构建

[平台编译日志](https://github.com/ioOvOoi/godot/actions/runs/49555729827) 报告找不到 PresentDepth.h 和 ResourceMetrics.h。按 main/main.cpp 的模块宏约定，五个编译单元只在启用模块时包含扩展头并调用探针。无模块时按有效尺寸直接创建纹理、执行原生不透明绘制和围栏等待。GitNexus 旧索引不能区分预处理分支，以源码条件与无模块平台编译为准。回退本次修改会重新引入外部头依赖。

```mermaid
flowchart LR
 A[修改：渲染源码格式与拼写] --> C[保留：静态检查]
 B[新增：Fork 工具目录归属] --> C
 C --> D[保留：平台构建]
 D --> E[修改：判断管线模块是否启用]
 E -->|启用| F[保留：探针与绘制扩展]
 E -->|未启用| G[新增：跳过扩展并执行原生路径]
 style E fill:#ffe083,color:#111
 style F fill:#ddd,color:#111
 style G fill:#99e09a,color:#111
 style A fill:#ffe083,color:#111
 style B fill:#99e09a,color:#111
 style C fill:#ddd,color:#111
 style D fill:#ddd,color:#111
```
