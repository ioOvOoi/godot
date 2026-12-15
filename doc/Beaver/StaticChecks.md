# 渲染管线静态检查

[基线运行](https://github.com/ioOvOoi/godot/actions/runs/49545893737) 在平台构建前失败。按 `.pre-commit-config.yaml` 用 clang-format 23.1.5 分别处理 C++ 和 GLSL，将局部变量拼写统一为 neighbor，并给 Fork 的 `.pi` 目录指定仓库负责人。保留原有检查规则。GitNexus 调用关系沿用渲染管线图，本次仅改局部名称、格式与归属，无函数签名变化。

```mermaid
flowchart LR
 A[修改：渲染源码格式与拼写] --> C[保留：静态检查]
 B[新增：Fork 工具目录归属] --> C
 C --> D[保留：平台构建]
 style A fill:#ffe083,color:#111
 style B fill:#99e09a,color:#111
 style C fill:#ddd,color:#111
 style D fill:#ddd,color:#111
```
