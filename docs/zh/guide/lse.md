# 脚本支持(LSE)

::: warning
该部分为配套 mod
[BUL-LegacyRemoteCallApi](https://github.com/neverforward/BUL-LegacyRemoteCallApi)的内容
:::


## 环境要求

- 带 LeviLamina client 26.60.x 的 Minecraft 基岩版 GDK 客户端(1.26.60.x)
- 安装[LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine)和[本Mod](https://github.com/neverforward/BUL-LegacyRemoteCallApi)

## 命令

| 函数 | 含义 |
| --- | --- |
| `ui.open(document)` | 用对象构建并显示窗口 |
| `ui.close()` | 关闭窗口(Esc 效果相同) |
| `ui.isOpen()` | 当前是否有窗口 |
| `ui.pollEvent()` / `ui.pollEvents()` | 取一个事件,或取走队列里全部事件 |
| `ui.setText(id, text)` | 标签、按钮、徽章、输入框、链接、滑块的值 |
| `ui.getText(id)` | 当前文本 |
| `ui.setValue(id, value)` | 输入框、下拉框、单选组、颜色选择器、滑块 |
| `ui.getValue(id)` | 它的值;开关返回 `"true"` / `"false"` |
| `ui.setChecked(id, checked)` | 复选框、开关 |
| `ui.getChecked(id)` | 复选框 / 开关是否打开 |
| `ui.setEnabled(id, enabled)` | 启用或禁用控件(连同 field 的子控件) |
| `ui.exists(id)` / `ui.ids()` | id 是否在窗口里,以及全部 id |
| `ui.setTheme(document)` | 替换主题 token |
| `ui.getTheme()` | 当前主题对象 |
| `ui.lastError()` | 上一次调用为什么失败,成功时是 `""` |
| `ui.apiVersion()` / `ui.version()` | API 代数,以及编译时对应的 BedrockUILib 版本 |

## 限制

- 打开时会整棵树重建:之后改单个控件用命令,不要靠重开来更新。
- 文档最多嵌套 32 层;表格最多寻址 64 行或列。
- 事件必须在游戏线程轮询;不轮询也能正常显示,只是收不到输入。

文档格式(节点类型、基础属性、style 对象、主题 token)、每种事件形状和完整命令清单位于配套项目的 README:

- [BUL-LegacyRemoteCallApi(English)](https://github.com/neverforward/BUL-LegacyRemoteCallApi#readme)
- [BUL-LegacyRemoteCallApi(中文)](https://github.com/neverforward/BUL-LegacyRemoteCallApi/blob/main/README.zh.md)
