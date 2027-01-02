# 面包屑

用分隔符隔开的一串页面名，例如 `Home / Settings / Audio`。

## 代码演示

```cpp
#include "bul/Widget.h" // Breadcrumb 和其他控件

auto trail = std::make_unique<bul::Breadcrumb>();
trail->item("Home", [] { /* 跳回首页 */ });
trail->item("Settings", [] { /* 跳到设置 */ });
trail->item("Audio"); // 最后一项是当前页

// 换一种分隔符：
trail->separator(">");

// 或者用 spec builder：
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.breadcrumb({"Home", "Settings", "Audio"}, [](bul::Breadcrumb& crumb) {
        crumb.onItemClick(0, [] { /* Home */ });
        crumb.onItemClick(1, [] { /* Settings */ });
    });
});
```

或用脚本：

```js
ui.open({
  root: {
    type: "breadcrumb",
    id: "trail",
    separator: ">",
    items: [
      { text: "Home", value: "home", clickable: true },
      { text: "Settings", value: "settings", clickable: true },
      { text: "Audio" }
    ]
  }
});
```

点击链接项会上报 `{ type: "click", id: "trail", value: "home" }`。

## 图片

![面包屑导航](/components/breadcrumb.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `item(text, onClick = {})` | 追加一项；带回调时它是链接，除非它是最后一项。 |
| `separator(text)` / `separator()` | 项与项之间画的分隔符，默认 `/`。 |
| `onItemClick(index, fn)` | 替换第 `index` 项的回调；越界时什么也不做。 |
| `items()` / `count()` / `clear()` | 整条路径。 |
| `isLink(index)` | 该项是否带回调且不是当前页。 |

### Spec 树

| 成员 | 含义 |
| --- | --- |
| `ui.breadcrumb({...}, configure)` | builder：按文本列表创建路径并执行 `configure`。 |
| `spec::Breadcrumb` | 结构体节点：`separator`、`items`（每项 `{ text, onClick }`）。 |

## 其他

最后一项是当前页：变淡的 `Label`，永远不会执行点击回调。前面带回调的项是链接按钮（`Button::Type::Link`、`Size::XSmall`）：平时是普通文字，悬停时变成强调色，点击时执行回调。没有回调的项是普通标签。没有任何链接时，整个控件不可交互。

`Breadcrumb` 是组合控件（见 [自定义控件](./custom-widgets)）：整条路径是一行水平的 `Stack`，里面是链接 `Button` 和变淡的 `Label`（当前页和分隔符），各部分自己绘制、自己处理事件。路径的修改会在下次测量或布局时生效，所以链接的回调里可以安全地改动路径。

各项排在同一行里，每项左右各留 4 单位、上下各 2 单位内边距，分隔符两侧各留 2 单位，文字使用主题字体缩放的 0.85 倍。样式里的 `color` 会覆盖所有项的文字颜色，其余外观跟随主题。

## FAQ

**为什么最后一项点了没反应？** 它是当前页。在它后面再追加一项，它就会变成链接。

**怎么改分隔符？** 用 `separator(">")`，或在 spec 节点上设置 `separator`。

**怎么给某一项加回调？** 在 `item(text, fn)` 里传，或者之后调用 `onItemClick(index, fn)`（builder 的 `configure` 回调就是这样用的）。
