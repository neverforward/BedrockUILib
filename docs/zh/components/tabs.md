# 标签页

可切换面板的标签页容器：一条标签栏加一个内容区，显示当前活动标签的面板控件。风格支持普通、卡片、带边框卡片，标签栏可放在上 / 右 / 下 / 左任一侧，支持等宽撑开、关闭、新增，每个面板可禁用或延迟创建内容。

## 代码演示

```cpp
#include "bul/Widget.h" // Tabs 和其他控件

auto tabs = std::make_unique<bul::Tabs>();
tabs->type(bul::Tabs::Type::Card);
tabs->tabPosition(bul::Tabs::Position::Top);
tabs->editable(true); // 显示 + 按钮和关闭按钮

auto pane = [](std::string text) { return std::make_unique<bul::Label>(std::move(text)); };
tabs->pane("user", "User", pane("User settings"));
tabs->pane("config", "Config", pane("General configuration"), true); // 禁用
tabs->pane("task", "Task", pane("Background tasks"));

tabs->beforeLeave([](std::string const& next, std::string const& current) {
    return true; // 返回 false 则阻止切换
});
tabs->onTabClick([](std::string const& name) {});
tabs->onTabChange([](std::string const& activeName) {});
tabs->onTabRemove([](std::string const& name) {});
tabs->onTabAdd([](std::string const& name) {});
tabs->onEdit([](std::string const& name, bul::Tabs::Edit edit) {});
```

或用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.tabs([](bul::Tabs& tabs) {
        tabs.pane("one", "One", std::make_unique<bul::Label>("First pane"));
        tabs.pane("two", "Two", std::make_unique<bul::Label>("Second pane"));
    });
});
```

## 图片
![](/components/tabs.webp)
## API

### 选项

| 成员 | 含义 | 默认值 |
| --- | --- | --- |
| `active(name)` / `active()` | 当前活动标签的 name（绑定值）；代码写入不触发事件。 | 第一个面板的 name |
| `currentName()` | 活动 name 的只读别名。 | — |
| `defaultValue(name)` / `defaultValue()` | 在显式选择活动标签之前，添加面板时优先选中的初始标签。 | — |
| `type(Type)` / `type()` | 风格：`Default`、`Card` 或 `BorderCard`。 | `Default` |
| `closable(bool)` / `closable()` | 每个标签都显示关闭按钮。 | `false` |
| `addable(bool)` / `addable()` | 显示新增（`+`）按钮，点击可新增标签。 | `false` |
| `editable(bool)` / `editable()` | 同时开启关闭和新增。 | `false` |
| `tabPosition(Position)` / `tabPosition()` | 标签栏位置：`Top`、`Right`、`Bottom` 或 `Left`。 | `Top` |
| `stretch(bool)` / `stretch()` | 标签等分标签栏的完整宽度（上 / 下）或高度（左 / 右）。 | `false` |
| `beforeLeave(fn)` | `bool(next, current)`：返回 `false` 阻止切换。 | — |
| `tabindex(int)` / `tabindex()` | 标签栏的焦点顺序提示。 | `0` |

### 事件

| 事件 | 回调参数 |
| --- | --- |
| `onTabClick(fn)` | 被点击标签的 name（禁用标签不触发）。 |
| `onTabChange(fn)` | 活动标签变化后新的 name。 |
| `onTabRemove(fn)` | 被移除标签的 name。 |
| `onTabAdd(fn)` | 新标签的 name。 |
| `onEdit(fn)` | `(name, Edit::Add / Edit::Remove)`。 |

### 面板

| 成员 | 含义 |
| --- | --- |
| `pane(name, label, content = nullptr, disabled = false)` | 添加标签和它的面板内容控件。 |
| `pane(Pane)` | 用结构体添加面板：`name`、`label`、`content`、`factory`、`disabled`、`closable`、`lazy`。 |
| `content(name, unique_ptr<Widget>)` | 设置或替换面板内容。 |
| `content(name, factory)` | 设置工厂函数，在首次激活时创建内容（配合 `lazy`）。 |
| `tabClosable(name, bool)` | 只给某个标签显示关闭按钮。 |
| `label(name, text)` | 修改标签标题。 |
| `remove(name)` | 移除面板；活动面板被移除后活动权交给相邻标签。 |
| `count()` | 面板数量。 |

### Builder

| 成员 | 含义 |
| --- | --- |
| `ui.tabs(configure)` | 创建 `Tabs` 并执行 `configure`（在里面添加面板）。 |

## 其他

- **普通风格**：标签栏朝内容区的那一边有一条分隔线，活动标签上有 2 单位宽的活动条（上/下位置在文字下方，左/右位置在侧边）。活动标签文字用强调色，悬停文字也用强调色。
- **卡片风格**：每个标签是带边框的格子，活动标签与内容框连成一体。**带边框卡片**：整个控件有外框，标签栏底色为按钮底色，内容区为面板底色。
- **可编辑**：标签栏末尾显示 `+` 按钮，点击后新增 name 为 `tab-N`、标题为 `New Tab` 的标签并设为活动；可关闭标签上显示 `×`，关闭活动标签后会自动选中下一个可用的相邻标签。
- **键盘**：标签栏获得焦点时，Left / Up 和 Right / Down 切换到上一个 / 下一个可用标签，Home / End 跳到第一个 / 最后一个可用标签；禁用的标签会被跳过。
- 点击标签触发 `onTabClick`；切换活动标签前先询问 `beforeLeave`，通过后触发 `onTabChange`；`beforeLeave` 不会阻止代码直接调用 `active(name)`。
- 只有活动面板的控件会参与布局、绘制、命中测试以及焦点 / 弹出层 / 滚轮事件；未激活的面板控件仍保留在内存里，但从控件树下摘下，切换离开时焦点、悬停和指针捕获会自动释放。`lazy` 面板首次激活时才创建内容。
- 不支持：过渡动画、自定义新增/关闭图标插槽、标题插槽，以及暴露内部标签栏引用。

## FAQ

**怎么用自定义 name 或之后设置内容？** 用 `pane(Pane)` 传入 `name`、`label`、`content`（或 `factory`），或用 `content(name, ...)` 给已有面板设置控件。

**怎么只让某一个标签有关闭按钮？** 保持 `closable(false)`，对那个面板调用 `tabClosable("name", true)`。

**为什么点击标签没有切换？** 它被禁用了，或者 `beforeLeave` 对这次切换返回了 `false`。

**新增的标签叫什么名字？** `+` 按钮创建 `tab-1`、`tab-2`……，标题为 `New Tab`，可以用 `label(name, text)` 改名。
