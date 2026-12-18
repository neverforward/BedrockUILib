# 快速开始

BedrockUILib 是 [LeviLamina](https://github.com/LiteLDev/LeviLamina) 的客户端UI库。

## 开发要求

- Windows x64、通过 LeviLauncher 启动的 Minecraft Bedrock GDK 客户端（1.26.60.x）。
- [xmake](https://xmake.io) + clang-cl、C++20。
- LeviLamina 客户端 26.60.x。

## 构建

```bash
xmake f -y -p windows -a x64 -m release --target_type=client
xmake build BedrockUILib
```

产物在 `bin/BedrockUILib/`。

## 测试

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILibTests
xmake run BedrockUILibTests
```

项目规则见
[CONTRIBUTING.md](https://github.com/neverforward/BedrockUILib/blob/main/CONTRIBUTING.md)。

## Demo

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILib
```

![Demo Page](/demo_page.webp)

把 `bin/BedrockUILib/` 拷到 `<实例>/mods/BedrockUILib/`，进游戏后：

- **F6** 打开Demo



## API导出

库是一个带导出 C++ API 的 DLL（`bul/Export.h`）：消费者模组把 `src/` 和
`src-client/` 加入 include 路径、链接构建产物旁边的 `BedrockUILib.lib`，并且要用
相同的编译工具链和 LeviLamina SDK 版本（C++ ABI 跨 dll）。细节见
[API 导出](/zh/components/api-export)。

## 文档地图

| 文档 | 回答什么 |
| --- | --- |
| [组件](/zh/components/) | 控件库：布局、表单字段、每个控件、样式分层和声明式 spec 树。 |
| [脚本支持（LSE）](/zh/guide/lse) | 用 JavaScript、Lua 或 Python 插件拿到同一套控件：JSON 窗口文档、事件和命令。 |
| [架构](/zh/architecture) | 模块划分、输入/光标/文本的限制，以及哪些有单测、哪些在游戏里验证。 |

## 许可证

MIT（见 [LICENSE](https://github.com/neverforward/BedrockUILib/blob/main/LICENSE)）。
