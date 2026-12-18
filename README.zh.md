# BedrockUILib

面向 LeviLamina 的纯客户端前置库。其他客户端模组可以用它基于游戏自己的 UI 栈创建屏幕、面板和 HUD 元素——和游戏画信息框、设置面板用的是同一套东西。它不是叠在游戏画面上的覆盖层窗口，所有渲染都在游戏的 UI pass 之内。

## 环境要求

- Windows x64，Minecraft 基岩版 GDK 客户端（1.26.60.x），通过 LeviLauncher 启动。
- [xmake](https://xmake.io) + clang-cl，C++20。
- LeviLamina client 26.60.x。

## 构建

```bash
xmake f -y -p windows -a x64 -m release --target_type=client
xmake build BedrockUILib
```

产物在 `bin/BedrockUILib/`

## 测试

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILibTests
xmake run BedrockUILibTests
```

测完之后要重新配置回 release（`--tests=n`）再编模组本体，规则见 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 演示面板（仅 `--tests=y`）

发布构建不包含演示面板：只有开启测试时 `src-demo/` 才会加进模组目标。游戏内验证：

```bash
xmake f -y -p windows -a x64 -m debug --tests=y --target_type=client
xmake build BedrockUILib
```

  `bin/BedrockUILib/` 拷到 `<实例>/mods/BedrockUILib/`，启动游戏后：

- **F6** 开关面板；
- **Esc** 关闭面板。

## 脚本支持（LSE）

客户端里的 LSE 插件也能画同样的窗口，走配套 mod [BUL-LegacyRemoteCallApi](https://github.com/neverforward/BUL-LegacyRemoteCallApi)。它链接本库，  JSON 窗口文档 API 经 LegacyRemoteCall 公开出去，脚本导入层也放在它自己的目录里：

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");
ui.open({ root: { type: "column", children: [
    { type: "label", text: "你好" },
    { type: "button", id: "ok", text: "确定" }
]}});
```

库本身不含任何脚本引擎，没装 LSE 的客户端照旧加载。拆分说明见 [脚本支持（LSE）](https://neverforward.github.io/BedrockUILib/zh/guide/lse)，文档格式和命令清单见[配套项目的 README](https://github.com/neverforward/BUL-LegacyRemoteCallApi/blob/main/README.zh.md)。

## 文档

文档是 `docs/` 下的 VitePress 站点（根目录英文，`docs/zh/` 中文）：

```bash
cd docs
npm install
npm run dev      # 本地预览
npm run build    # 静态站点生成到 docs/.vitepress/dist/
```

在线地址：<https://neverforward.github.io/BedrockUILib/>，由
`.github/workflows/docs.yml` 发布到 GitHub Pages（需在仓库
`Settings -> Pages -> Source` 选 `GitHub Actions`）。

## 版本

0.x 期间只保证源码兼容。

## 许可证

MIT（见 [LICENSE](LICENSE)）。