# 导航菜单

导航菜单：纵向列表或横向栏，包含普通项、分组和子菜单。纵向菜单点击后在原地展开子菜单；横向菜单（以及折叠后的纵向菜单）以弹出层形式打开子菜单，支持悬停或点击触发。

## 代码演示

```cpp
#include "bul/Widget.h" // NavMenu 和其他控件

auto menu = std::make_unique<bul::NavMenu>();
menu->mode(bul::NavMenu::Mode::Horizontal);
menu->trigger(bul::NavMenu::Trigger::Hover);
menu->active("home");

bul::NavMenuItem work;
work.index = "work";
work.title = "My work";
bul::NavMenuItem more;
more.index    = "more";
more.title    = "More";
more.children = {{.index = "more-1", .title = "Option A"}, {.index = "more-2", .title = "Option B"}};
work.children = {{.index = "work-1", .title = "Option 1"}, {.index = "work-2", .title = "Option 2"}, more};

menu->item("home", "Processing");
menu->item(work);
menu->item("messages", "Messages", {}, true); // disabled
menu->onSelect([](std::string const& index, std::vector<std::string> const& path) {
    // path 为从根到该菜单项的 index 路径，如 {"work", "more", "more-1"}
});
menu->onOpen([](std::string const& index, std::vector<std::string> const& path) {});
menu->onClose([](std::string const& index, std::vector<std::string> const& path) {});
```

或用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.navMenu([](bul::NavMenu& menu) {
        menu.item("home", "Processing");
        menu.item("orders", "Orders");
        menu.onSelect([](std::string const& index, std::vector<std::string> const&) {});
    });
});
```

或用脚本：

```js
ui.open({
  root: {
    type: "navmenu",
    id: "menu",
    mode: "horizontal",
    trigger: "hover",
    active: "home",
    items: [
      { index: "home", title: "Processing" },
      { index: "work", title: "My work", children: [
        { index: "work-1", title: "Option 1" },
        { index: "work-2", title: "Option 2" }
      ]},
      { index: "messages", title: "Messages", disabled: true }
    ]
  }
});
```

选中菜单项会上报 `{ type: "select", id: "menu", value: "work-1", path: ["work", "work-1"] }`；
子菜单展开/收起上报 `submenu-open` / `submenu-close`，同样带 `value` 和 `path`。

## 图片

![带子菜单的横向与纵向导航菜单](/components/nav_menu.webp)

## API

### 菜单选项

| 成员 | 含义 |
| --- | --- |
| `mode(Mode)` / `mode()` | `Vertical`（默认）或 `Horizontal`。 |
| `collapse(bool)` / `collapse()` | 把纵向菜单折叠成图标（每项的 `icon`，没有时取标题首字符）；横向菜单忽略。 |
| `background(Rgba)` | 菜单背景（默认主题按钮底色；弹出层未设置时用面板底色）。 |
| `textColor(Rgba)` | 普通菜单项文字颜色。 |
| `activeTextColor(Rgba)` | 选中项文字颜色（横向菜单的下划线也用这个颜色）。 |
| `active(std::string)` / `active()` | 当前选中项；代码写入不触发 `onSelect`。 |
| `opened(indices)` / `opened()` | 以代码展开的子菜单（默认展开项）。 |
| `uniqueOpened(bool)` / `uniqueOpened()` | 同一时间只保持一个子菜单展开。 |
| `trigger(Trigger)` / `trigger()` | 弹出层触发方式：`Hover`（默认）或 `Click`（仅横向 / 折叠菜单有效）。 |
| `hideDelay(seconds)` / `hideDelay()` | 仅悬停模式：指针离开弹出层（或嵌套弹层）后延迟多久再关闭，方便指针跨过菜单项与弹出层之间的间隙。默认 `0.3` 秒；`0` 立即关闭。 |
| `router(bool)` / `router()`、`attachRouter(Router&)` | 路由模式：选中菜单项时让绑定的 `Router` 跳到该项的 `route`（为空时用 `index`）。 |
| `collapseTransition(bool)` / `collapseTransition()` | 为接口兼容保留；折叠是立即生效的。 |
| `open(index)` / `close(index)` | 按 index 展开或收起某个子菜单，触发 `onOpen` / `onClose`。 |

### 事件

| 事件 | 回调参数 |
| --- | --- |
| `onSelect(fn)` | 选中项的 index 以及 index 路径。 |
| `onOpen(fn)` | 展开的子菜单 index 以及 index 路径。 |
| `onClose(fn)` | 收起的子菜单 index 以及 index 路径。 |

### 菜单项

| 成员 | 含义 |
| --- | --- |
| `item(NavMenuItem)` | 用结构体添加普通项、子菜单或分组。 |
| `item(index, title, icon = {}, disabled = false, route = {})` | 添加一个普通项。 |
| `subMenu(NavMenuItem)` | 添加子菜单（带 children 的项）。 |
| `group(title, items = {})` | 添加不可选的分组标题及其下的菜单项。 |

`NavMenuItem` 字段：`index`（普通项 / 子菜单的唯一标志）、`title`、`icon`（标题前的小图标，折叠时单独显示）、`route`（路由模式下的路径）、`disabled`、`children`。带 children 的项是子菜单；children 非空且 index 为空的是分组。

### Spec 树

| 成员 | 含义 |
| --- | --- |
| `ui.navMenu(configure)` | builder：创建菜单并执行 `configure`。 |
| `spec::NavMenu` | 结构体节点：`mode`、`collapse`、`background`、`textColor`、`activeTextColor`、`active`、`opened`、`uniqueOpened`、`trigger`、`hideDelay`、`router`、`collapseTransition`、`items`、`onSelect`、`onOpen`、`onClose`。 |

## 其他

- **纵向**菜单点击后在原地展开子菜单，子项带缩进，再次点击收起（或受 `uniqueOpened` 限制）；禁用项和分组标题不响应点击。
- **横向**菜单从左到右排列，子菜单在下方弹出面板。`Trigger::Hover` 时弹出层跟随指针，支持嵌套子菜单（在对应行右侧再弹出面板），指针离开后先等 `hideDelay`（默认 0.3 秒）再关闭，方便指针跨过菜单项与弹出层之间的间隙；`Trigger::Click` 时点击打开、点击外部关闭。选中项有下划线。
- **折叠纵向**菜单每项只显示一个图标；点击子菜单的图标会在右侧弹出它的子项。
- 弹出层打开期间菜单会抢占指针（和 `Select` 一样），点外部只会关闭弹出层而不会点到后面的控件；按 Escape 也会关闭（`dismissOverlay`）。
- 弹出层不受菜单 bounds 裁剪，作为 overlay 画在窗口之上。

## FAQ

**悬停模式的子菜单怎么不保持展开？** 悬停弹出层在指针离开菜单及其弹出层后会先等 `hideDelay`（默认 0.3 秒）再关闭；可用 `hideDelay` 调整，`hideDelay(0)` 立即关闭，想让弹出层一直开到点击则用 `trigger(Trigger::Click)`。

**怎么用代码选中菜单项？** `active(index)` 只改变高亮；要像点击一样触发，请调用 `menu.activateAt(...)`，或在 `onSelect` 里处理选中逻辑并同步 `active(index)`。

**怎么做路由跳转？** 调用 `attachRouter(router)` 绑定 `Router`、打开 `router(true)`，并给菜单项设置 `route`（或直接用 index 作为路径）。
