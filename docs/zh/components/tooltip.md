# 文字提示

悬停（或手动控制）时在控件旁显示一个文字气泡。`Tooltip` 包裹一个触发控件，并把指针、键盘和文本输入转发给它，所以包一层不会改变控件原本的用法。

## 代码演示

```cpp
#include "bul/Widget.h" // Tooltip 和其他控件

auto tip = std::make_unique<bul::Tooltip>(
    std::make_unique<bul::Button>("悬停我", [] {})
);
tip->content("Top Left 提示文字");
tip->placement(bul::Tooltip::Placement::TopStart);
tip->effect(bul::Tooltip::Effect::Dark);
tip->openDelay(0.2f);  // 秒
tip->hideAfter(1.5f);  // 秒，0 表示不自动隐藏
```

或用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.tooltip("悬停我", "提示文字", [](bul::Tooltip& tip) {
        tip.placement(bul::Tooltip::Placement::Top);
        tip.effect(bul::Tooltip::Effect::Light);
    });
});
```

或用脚本：

```js
ui.open({
  root: {
    type: "tooltip",
    id: "tip",
    content: "Top Start 提示文字",
    placement: "top-start",
    effect: "dark",
    openDelay: 0.2,
    hideAfter: 1.5,
    trigger: { type: "button", id: "hover-me", text: "悬停我" }
  }
});
```

## 图片

![显示在控件上方的文字提示气泡](/components/tooltip.webp)

## API

### 选项

| 成员 | 含义 | 默认值 |
| --- | --- | --- |
| `content(text)` / `contentText()` | 气泡文字；按最大宽度自动换行，`\n` 换行 | — |
| `effect(Effect)` / `effect()` | 气泡主题：`Dark` 或 `Light` | `Dark` |
| `placement(Placement)` / `placement()` | 出现位置：`Top`、`TopStart`、`TopEnd`、`Bottom`、`BottomStart`、`BottomEnd`、`Left`、`LeftStart`、`LeftEnd`、`Right`、`RightStart`、`RightEnd` | `Bottom` |
| `visible(bool)` / `visible()` | 代码显示或隐藏气泡；`show()` / `hide()` 是简写 | `false` |
| `disabled(bool)` / `disabled()` | 禁用后悬停和 `visible(true)` 都不会显示 | `false` |
| `offset(float)` | 控件与气泡之间额外的距离 | `0` |
| `showArrow(bool)` / `showArrow()` | 是否绘制气泡上的箭头 | `true` |
| `openDelay(seconds)` / `openDelay()` | 悬停后等待多久再出现（0 立即） | `0` |
| `hideAfter(seconds)` / `hideAfter()` | 出现后多久自动隐藏（0 永不）；需要指针离开后再进入才会重新出现 | `0` |
| `manual(bool)` / `manual()` | 手动模式：悬停不显示也不隐藏，用 `visible` 控制 | `false` |
| `enterable(bool)` / `enterable()` | 指针能否移进气泡里保持提示打开 | `true` |

### 成员

| 成员 | 含义 |
| --- | --- |
| `Tooltip(trigger)` | 包裹 `trigger`；为空时什么都不画。 |
| `content(Widget)` / `content()` | 继承自 `Composite`：替换或取回被包裹的触发控件。 |
| `children()` | 被包裹的触发控件。 |
| `bubbleRect()` / `arrowRect()` | 最近一次 layout 后气泡和箭头的矩形。 |

### Builder

| 成员 | 含义 |
| --- | --- |
| `ui.tooltip(triggerText, content, configure)` | 添加一个带提示的 Label；`configure` 可设置位置、主题、延迟等。 |
| `ui.add(std::make_unique<bul::Tooltip>(trigger))` | 包裹任意手动构建的控件。 |

## 其他

- 位置相对被包裹控件的 bounds 计算：`*-start` 让气泡起始边对齐控件起始边，`*-end` 对齐结束边，其余位置在对应轴上居中；箭头始终在气泡朝向控件的那一边，并跟随控件中心（限制在气泡范围内）。
- 气泡显示时是 overlay，画在窗口之上。`enterable(true)` 时气泡会抢占指针（像弹出层一样），所以指针从控件移进气泡时提示保持打开；`enterable(false)` 时离开控件即隐藏。
- 包裹不会破坏控件交互：点击、拖拽、释放、悬停、焦点、按键、输入字符、滚轮和 Tab 焦点循环都会转发给被包裹的控件，它自己的事件照常触发。
- 显示/隐藏的计时由宿主每帧发给被悬停控件的指针采样驱动，所以 `openDelay` 和 `hideAfter` 从指针进入或气泡出现的那一帧开始计时。
- 不支持：CSS 过渡动画、定位引擎参数、独立的气泡类名和单独的 tabindex；气泡由控件自己绘制，键盘焦点跟随被包裹的控件。

## FAQ

**为什么悬停不显示？** 可能被 `disabled` 了、开了 `manual(true)`（此时悬停无效），或者 `openDelay` 还没到。

**为什么指针还在附近气泡就消失了？** 设置了 `hideAfter`，到时自动隐藏；把指针移出控件再移回来即可重新显示。

**能给 Input 或 Button 加提示吗？** 可以：用 `std::make_unique<bul::Tooltip>(std::move(control))` 包起来；点击、拖拽、焦点、输入和滚轮都会转发给被包裹的控件。
