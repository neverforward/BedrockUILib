# 折叠面板

可展开收起的面板列表：每一项是一行标题栏，带标题和一个展开指示器（收起时朝右、展开时朝下的箭头），以及展开时显示的内容控件。手风琴模式下同一时间只能展开一项。

## 代码演示

```cpp
#include "bul/Widget.h" // Collapse 和其他控件

auto collapse = std::make_unique<bul::Collapse>();
collapse->accordion(false); // true 时同一时间只展开一项
collapse->expandIconPosition(bul::Collapse::IconPosition::Right);

auto body = [](std::string text) { return std::make_unique<bul::Label>(std::move(text)); };
collapse->item("consistency", "Consistency", body("Consistent within the interface."));
collapse->item("feedback", "Feedback", body("Show the result of every action."));
collapse->item("disabled", "Disabled", body("Cannot be opened."), true);
collapse->activeNames({"consistency"});

collapse->beforeCollapse([](std::vector<std::string> const& next, std::vector<std::string> const& current) {
    return true; // 返回 false 则阻止本次变化
});
collapse->onChange([](std::vector<std::string> const& activeNames) {});
```

或用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.collapse([](bul::Collapse& collapse) {
        collapse.item("one", "One", std::make_unique<bul::Label>("First panel"));
        collapse.item("two", "Two", std::make_unique<bul::Label>("Second panel"));
        collapse.activeNames({"one"});
    });
});
```

## 图片
![](/components/collapse.webp)

## API

### 选项

| 成员 | 含义 | 默认值 |
| --- | --- | --- |
| `accordion(bool)` / `accordion()` | 是否手风琴模式，同一时间只展开一项；开启时只保留第一个活动名称。 | `false` |
| `expandIconPosition(IconPosition)` / `expandIconPosition()` | 展开指示器在标题栏的哪一侧：`Left` 或 `Right`。 | `Right` |
| `activeNames(names)` / `activeNames()` | 当前展开项的名称列表（绑定值），手风琴模式下最多保留一个；代码写入不触发事件。 | 空 |
| `setActiveNames(names)` | 与 `activeNames(names)` 相同。 | — |
| `beforeCollapse(fn)` | `bool(next, current)`：返回 `false` 则阻止本次切换。 | — |

### 事件

| 事件 | 回调参数 |
| --- | --- |
| `onChange(fn)` | 变化后的展开项名称列表；手风琴模式下为空或只含一个名称。 |

### 面板项

| 成员 | 含义 |
| --- | --- |
| `item(name, title, content = nullptr, disabled = false)` | 添加一项：唯一名称、标题、可选的内容控件和禁用标志。 |
| `item(Item)` | 用结构体添加一项：`name`、`title`、`content`、`icon`、`disabled`。 |
| `title(name, text)` | 修改某一项的标题文字。 |
| `content(name, unique_ptr<Widget>)` | 设置或替换某一项的内容控件。 |
| `icon(name, text)` | 用自定义图标文字替换默认箭头，绘制在指示器位置。 |
| `disabled(name, bool)` | 禁用或启用某一项。 |
| `remove(name)` | 移除一项，同时把它从活动名称里去掉。 |
| `count()` | 面板项数量。 |
| `isActive(name)` | 某一项当前是否展开。 |

### Builder

| 成员 | 含义 |
| --- | --- |
| `ui.collapse(configure)` | 创建一个 `Collapse` 并执行 `configure`（在其中添加面板项）。 |

## 其他

- 标题栏高度为 `max(24, 行高 + 12)`，在控件边界内纵向排列，每一项下方有一条 1 单位的分隔线。展开的内容区左右各内缩 12 单位，下方留出 8 单位。
- 展开指示器是细箭头：收起时朝右，展开时朝下。悬停或聚焦标题栏时用按钮底色填充，文字和图标变成强调色；禁用的标题文字变淡，并忽略点击与键盘焦点。
- 点击标题栏（或聚焦时按 Enter / Space）会依次调用 `beforeCollapse` 与 `onChange`；代码调用 `activeNames` / `setActiveNames` 不触发事件。
- 键盘：控件获得焦点后，Up / Down 在可用标题项之间移动（跳过禁用项），Home / End 跳到第一个 / 最后一个可用项。`setFocused(true)` 会把焦点放到第一个可用项。
- 只有展开项是活动的：其内容控件参与布局、绘制、命中测试以及焦点、浮层和滚轮事件。收起时内容控件仍然存活，但从控件树摘下，因此焦点、悬停和指针捕获会被释放。
- 添加名称已处于活动列表中的项会立即展开；在添加面板项之前用 `activeNames(names)` 设置的名称，在对应项加入后同样生效。
- 不支持：过渡动画、自定义标题控件插槽、暴露单个标题元素，以及 `beforeCollapse` 的异步 Promise 取消（钩子是同步的）。

## 常见问题

**怎么让某些面板初始展开？** 调用 `activeNames({"name"})`，在添加面板项之前或之后调用都可以。

**怎么让同一时间只展开一个？** 调用 `accordion(true)`；设置多个活动名称时只保留第一个。

**为什么点击标题没有反应？** 该项被禁用了，或者 `beforeCollapse` 对这次切换返回了 `false`。

**怎么用自定义展开图标？** 调用 `icon(name, "+")`（任意短文字图标），它会替换会旋转的默认箭头，`expandIconPosition` 仍决定图标在左侧还是右侧。

**切换后怎么收到通知？** `onChange(fn)` 会收到新的活动名称列表；手风琴模式下是空列表或只含一个名称。
