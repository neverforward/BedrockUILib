# 链接

纯文字链接：强调色文字加下划线，点击时执行回调。

## 代码演示

```cpp
#include "bul/Widget.h" // Link 和其他控件

auto link = std::make_unique<bul::Link>("Open settings", [] {
    // 跳转或打开某个界面
});
```

或者用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.link("Reset password", [] { /* ... */ });
});
```

或用脚本：

```js
ui.open({
  root: { type: "link", id: "settings", text: "Open settings", size: 1 }
});
```

点击链接会上报 `{ type: "click", id: "settings" }`。

## 图片

![纯文字链接](/components/link.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `Link(text, onClick = {})` | 创建链接；没有回调时就只是强调色文字。 |
| `text(value)` / `text()` | 显示的文字。 |
| `onClick(fn)` | 替换点击回调。 |
| `size(scale)` / `size()` | 相对主题基础文字大小的缩放；默认 1。 |

### Spec 树

| 成员 | 含义 |
| --- | --- |
| `ui.link(text, onClick, configure)` | builder：创建链接并执行 `configure`。 |
| `spec::Link` | 结构体节点：`text`、`onClick`。 |

## 其他

文字用主题的强调色绘制，下方有一条 1 单位高的下划线；鼠标悬停时下划线变为完全不透明。链接不可获得焦点，也没有键盘激活。内边距为左右 2 单位、上下 1 单位，文字用主题的字体缩放；样式里的 `color` 会覆盖强调色，`background` 或 `border` 会给它加上底或边框。

## FAQ

**为什么我的链接点了没反应？** 它没有回调。在构造时传一个，或调用 `onClick(fn)`，或 `ui.link(text, fn)`。

**怎么改它的颜色？** 设置样式 `color`（或主题 token），它会覆盖强调色。

**链接可以驱动 `Router` 吗？** 可以：捕获 router，在回调里调用 `navigate(path, section, query)`。
