# 按钮

触发一个动作

## 代码演示

```cpp
auto button = std::make_unique<bul::Button>("Apply", [] { /* 动作 */ });
button->type(bul::Button::Type::Secondary);
button->size(bul::Button::Size::Small);
```

Spec 层构建的是同一件东西：

```cpp
ui.button("Delete", [] {}, [](bul::Button& button) {
    button.type(bul::Button::Type::Destructive);
});
```


或使用脚本

```js
ui.open({ root: { type: "button", text: "Delete", variant: "destructive", size: "small" } });
```

## 图片

![触发一个动作](/components/buttons.webp)

## API

### 类型

类型决定表面、文字颜色和边框。

| 类型 | 表面 | 文字 | 边框 |
| --- | --- | --- | --- |
| `Default` | `primary`，悬停时 `primaryHover` | `primaryText` | 同表面色 |
| `Secondary` | `secondary`，悬停 `secondaryHover` | `text` | `panelBorder` |
| `Destructive` | `destructive`，悬停 `destructiveHover` | `destructiveText` | `destructive` |
| `Outline` | 透明，悬停时 `buttonHover` | `text`，悬停 `accent` | `panelBorder`，悬停 `accent` |
| `Link` | 无 | `text`，悬停 `accent` | 无 |

### 尺寸

`Size` 只改文字缩放和内边距，不改颜色。下表的高度按默认 9 单位字号计算；样式里的
`padding` 会替换这两组内边距。

| 尺寸 | 文字缩放 | 横向内边距 | 纵向内边距 | 高度 |
| --- | --- | --- | --- | --- |
| `XSmall` | 0.8 | 6 | 1 | 约 9 |
| `Small` | 0.9 | 8 | 3 | 约 14 |
| `Default` | 1.0 | 10 | 5 | 19 |
| `Large` | 1.15 | 14 | 8 | 约 26 |

### 成员

| 成员 | 含义 |
| --- | --- |
| `Button(text, onClick)` | 标签和动作；回调可以为空。 |
| `type(Type)` / `type()` | 上面的类型。 |
| `size(Size)` / `size()` | 上面的尺寸档位。 |
| `disabled(true)` / `disabled()` | 阻止点击、整体按半透明绘制并从焦点顺序里移除；`Field` 也能施加。 |
| `activate()` | 按钮可用时执行动作；点击做的就是这件事。 |
| `state(name)` | 应答 `disabled`，所以 `:disabled` 规则成立。 |

## 其他

### 布局

测量尺寸是文字加尺寸档位的内边距：宽度是文字宽度加两倍横向内边距，高度是一行加两倍
纵向内边距。样式属性优先：`padding` 用自己的内边距，`width` / `height` 固定尺寸，
`margin` 在四周留出空间。

### 外观

`type` 从主题取颜色，样式可以替换其中任意一项：

- `backgroundColor` 画表面（`Outline` 和 `Link` 本来是透明的，也会因此填上），
- `color` 画文字，
- `borderColor` / `borderWidth` 画边框，`borderRadius` 做圆角，
- `padding`、`margin`、`width`、`height`、`fontSize` 改几何，
- `opacity`、`visibility`、`display` 与所有控件一致。

悬停由宿主上报指针位置。规则是针对控件解析的，所以 `:hover` 就足以给按钮换色，不需要
回调：

```cpp
bul::setStyleSheet(bul::StyleSheet{
    {"Button.danger", {.backgroundColor = bul::Rgba::fromRgb(0xE5484D)}},
    {"Button.danger:hover", {.backgroundColor = bul::Rgba::fromRgb(0xC93C41)}},
});
```

禁用的按钮按半透明绘制并忽略点击；点它甚至不会移动焦点。

### 键盘

按钮目前是纯指针目标：宿主把点击交给指针下的控件，按钮自己不进入焦点顺序、也不处理
按键，所以 Tab 会跳过它，空格和回车没有反应。会改状态的控件（`Checkbox`、`Switch`、
`Select`、`Input`）都处理自己的按键；按钮是唯一没有键盘激活的控件。

### 主题 token

| Token | 出现位置 |
| --- | --- |
| `primary`、`primaryHover`、`primaryText` | 默认按钮 |
| `secondary`、`secondaryHover` | 次要按钮 |
| `destructive`、`destructiveHover`、`destructiveText` | 危险按钮 |
| `buttonHover` | 指针下的描边按钮 |
| `panelBorder` | 描边按钮和次要按钮的边框 |
| `accent` | 指针下的描边边框与链接文字 |
| `text` | 次要、描边、链接按钮的文字 |

## FAQ

**不想加新类型，怎么单独给按钮换色？** 在它的样式里设 `backgroundColor` 和
`color`，或者写一条 `Button.danger` 规则。

**为什么 Tab 会跳过按钮？** 按钮目前是纯指针目标：不进入焦点顺序、也不处理按键，
空格和回车没有反应。

**怎么让按钮占满一行？** `Stack` 的纵向布局会横向拉伸子控件，不用额外处理；
`Row` 里的按钮保持测量宽度。
