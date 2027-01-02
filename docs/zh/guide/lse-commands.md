# 命令

插件通过一个对象和窗口对话，导入一次：

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");
```

会失败的命令返回 `false` 或空值，`ui.lastError()` 说明原因。没有异常：过时的 id、类型不对的节点、重复开窗，都是 `false`，不是脚本引擎里的报错。

## 窗口

| 调用 | 参数 | 返回 |
| --- | --- | --- |
| `ui.open(document)` | [窗口文档](/zh/guide/lse-window) | `true`；已有窗口或文档无效时为 `false` |
| `ui.close()` | - | 原本有窗口时返回 `true` |
| `ui.isOpen()` | - | 当前是否有窗口 |

`open` 不会顶掉旧窗口：先 `close()`，或者用控件命令更新已开的窗口。

## 事件

| 调用 | 返回 |
| --- | --- |
| `ui.pollEvent()` | 最旧的一个[事件](/zh/guide/lse-events)，或 `null` |
| `ui.pollEvents()` | 队列里的全部事件，可能是 `[]` |

没有窗口时调用同样安全。

## 控件

id 就是文档里给的那个（没给的控件是 `auto-N`）。

| 调用 | 参数 | 返回 |
| --- | --- | --- |
| `ui.setText(id, text)` | id、字符串 | `true` 表示是 label / button / badge / input / link / slider |
| `ui.getText(id)` | id | 当前文本，id 不存在时为 `""` |
| `ui.setValue(id, value)` | id、字符串 | `true` 表示是 input / select / radio / colorpicker（`#RRGGBB` / `#AARRGGBB`）；slider 传数字字符串 |
| `ui.getValue(id)` | id | 值；复选框和开关返回 `"true"` / `"false"`，颜色选择器返回 `#RRGGBB` / `#AARRGGBB`，slider 返回数字字符串，link 返回文本，navmenu 返回当前 active 的 index |
| `ui.setChecked(id, checked)` | id、布尔 | `true` 表示是复选框或开关 |
| `ui.getChecked(id)` | id | 是否打开，不存在时为 `false` |
| `ui.setEnabled(id, enabled)` | id、布尔 | `true` 表示是 button / input / checkbox / switch / slider / select / radio / field / colorpicker / tooltip |
| `ui.exists(id)` | id | id 是否在已开窗口里 |
| `ui.ids()` | - | 已开窗口的全部 id，已排序 |

禁用 `field` 会连同它的子控件一起禁用；对子控件下命令仍返回 `true`。命令立即生效——下一帧就能看到——并且在宿主的树锁下执行，所以不会插进某一帧的中间，也不会比控件树活得久。

## 主题

| 调用 | 参数 | 返回 |
| --- | --- | --- |
| `ui.setTheme(document)` | [主题 token](/zh/guide/lse-window#主题-token)的任意子集 | `true` |
| `ui.getTheme()` | - | 当前主题对象；没有窗口时为 `null` |

`setTheme` 作用于已开的窗口；没写到的 token 保持原值。

## 元信息

| 调用 | 返回 |
| --- | --- |
| `ui.lastError()` | 上一次调用为什么失败，成功时为 `""` |
| `ui.apiVersion()` | 这套 API 的代数（当前 `1`） |
| `ui.version()` | 配套 mod 编译时对应的 BedrockUILib 版本 |

插件应该按 `apiVersion` 判断兼容性：它随 API 变化；`version` 跟随库的发布。

## 限制

- 同一时间只有一个窗口；已有窗口时 `open` 返回 `false`。
- 文档最多嵌套 32 层；参数个数和函数不匹配的调用会被丢弃。
- 参数类型不对时按该类型的默认值解析；枚举键里不认识的词回退到该键的默认值。
- 事件必须在游戏线程轮询；命令也不应在别的线程调用。
- 表格最多寻址 64 行或列。

这些功能在原生侧就是 `bul::editWindow` / `bul::queryWindow`，见[脚本支持（LSE）](/zh/guide/lse#c-那边)。
