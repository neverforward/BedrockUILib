# 消息框

警告、确认和输入框对话框：整屏遮罩、居中对话框（可带图标、右上角关闭按钮、带校验的输入框、取消 / 确定按钮）。弹框会显示在当前窗口之上并拦截对它的输入，关闭时报告是哪个操作关闭的。

## 代码演示

```cpp
#include "bul/MessageBox.h"

bul::MessageBoxOptions options;
options.title    = "确认";
options.message  = "删除该文件？此操作无法撤销。";
options.type     = bul::MessageBoxType::Warning;
options.callback = [](bul::MessageBoxAction action, std::string const& input) {
    // action 为 Confirm / Cancel / Close；input 为输入框文本（无输入框时为空）
};

bul::confirm(std::move(options));
```

带输入与校验的 prompt：

```cpp
bul::MessageBoxOptions options;
options.title             = "邮箱";
options.message           = "请输入邮箱地址";
options.inputPlaceholder  = "you@example.com";
options.inputValidator    = [](std::string const& value) {
    return value.find('@') != std::string::npos;
};
options.inputErrorMessage = "邮箱格式不正确";
options.callback          = [](bul::MessageBoxAction action, std::string const& input) { /* ... */ };

bul::prompt(std::move(options));
```

`showMessageBox(options)` 完全按传入的选项打开；`alert(options)` 只要确定按钮、点击遮罩和 Escape 不关闭、无输入框；`confirm(options)` 带取消和确定按钮、无输入框；`prompt(options)` 在 confirm 的基础上再开启输入框。

## 图片

![带图标和按钮的消息框对话框](/components/message_box.webp)

## API

### 选项

| 选项 | 含义 | 默认值 |
| --- | --- | --- |
| `title` | 对话框顶部标题 | — |
| `message` | 消息正文；按对话框宽度自动换行，`\n` 换行 | — |
| `type` | 正文旁的图标：`None`、`Success`、`Info`、`Warning`、`Error` | `None` |
| `showClose` | 显示右上角关闭按钮 | `true` |
| `showCancelButton` | 显示取消按钮 | `false`（`confirm` / `prompt` 为 `true`） |
| `showConfirmButton` | 显示确定按钮 | `true` |
| `cancelButtonText` | 取消按钮文字 | `Cancel` |
| `confirmButtonText` | 确定按钮文字 | `OK` |
| `distinguishCancelAndClose` | 默认情况下，关闭（关闭按钮、点遮罩、Escape）在显示取消按钮时报告为 `Cancel`，否则为 `Close`；设为 `true` 则总是报告 `Close` | `false` |
| `closeOnClickModal` | 点对话框外关闭 | `true`（`alert` 为 `false`） |
| `closeOnPressEscape` | Escape 关闭 | `true`（`alert` 为 `false`） |
| `showInput` | 显示单行输入框 | `false`（`prompt` 为 `true`） |
| `inputPlaceholder` | 输入框为空时的占位文字 | — |
| `inputValue` | 输入框初始文本 | — |
| `inputValidator` | `bool(std::string const&)`：返回 true 表示合法；false 显示 `inputErrorMessage` 并阻止确定 | — |
| `inputErrorMessage` | 校验失败时的提示文字 | `Input is invalid!` |
| `center` | 标题、正文和按钮居中排列，而不是左 / 右对齐 | `false` |
| `callback` | `void(MessageBoxAction, std::string const&)`：关闭后触发，参数为动作和输入框文本 | — |
| `beforeClose` | `bool(MessageBoxAction, std::string const&)`：关闭前触发，返回 `false` 则保持打开 | — |

### 函数

| 函数 | 含义 |
| --- | --- |
| `showMessageBox(options)` | 在当前窗口之上打开弹框（没有窗口时会为它打开一个）；客户端未就绪或已有弹框时返回 `false`。 |
| `alert(options)` / `confirm(options)` / `prompt(options)` | 便捷形式，按上表填入默认值。 |
| `messageBoxVisible()` | 当前是否有消息框打开。 |
| `closeMessageBox()` | 以 `Close` 动作关闭当前消息框（同样会走 `beforeClose` 和 `callback`）。 |

### 类型

| 类型 | 取值 |
| --- | --- |
| `MessageBoxAction` | `Confirm`、`Cancel`、`Close` |
| `MessageBoxType` | `None`、`Success`、`Info`、`Warning`、`Error` |

## 其他

- 弹框画在窗口（以及已打开的弹出层）之上，整屏加一层遮罩；关闭前窗口收不到输入，关闭后恢复原来的焦点。
- 关闭按钮、点击遮罩和 Escape 报告关闭动作（见 `distinguishCancelAndClose`）；取消按钮报告 `Cancel`；确定按钮（或回车）报告 `Confirm`。
- 开启 `showInput` 后，点击输入框进入编辑：输入、Backspace、Delete、Left / Right / Home / End、Ctrl+V、Ctrl+A / Ctrl+C / Ctrl+X 与 `Input` 走同一套剪贴板逻辑；回车确定，Escape 关闭。
- 设置了 `inputValidator` 时，编辑过程中和按确定时都会校验；不合法时弹框保持打开、显示提示文字且输入框仍可编辑。
- 不支持 HTML 片段消息、局部类名和 hashchange 关闭：对话框由控件库自己绘制。

## FAQ

**为什么 `showMessageBox` 返回 false？** 客户端还没就绪、窗口正在关闭，或者已经有一个消息框打开（同一时间只能有一个，请先关闭它）。

**怎么拿到 prompt 的输入内容？** `callback`（以及 `beforeClose`）的第二个参数就是输入框文本，在关闭时传入。

**`beforeClose` 能阻止关闭吗？** 能：返回 `false` 弹框保持打开、文本保留，这次动作被丢弃。

**怎么改对话框配色？** 它和窗口一样使用打开它的模块的主题；在该模块里调用 `setTheme` 即可。
