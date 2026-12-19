# Slider

在范围内选一个数字

## 代码演示

```cpp
auto slider = std::make_unique<bul::Slider>();
slider->text("Mic Volume: 100%");
slider->minimum(0.f);
slider->maximum(100.f);
slider->step(1.f);
slider->value(100.f);
// 标签就是普通文本；要显示数值就自己更新它。
auto* raw = slider.get();
slider->onValueChange([raw](float value) {
    raw->text("Mic Volume: " + raw->valueText() + "%");
});
field->control(std::move(slider));
```

或者使用 Spec 树

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.slider("Mic Volume: 100%", 100.f, [](bul::Slider& slider) {
        slider.maximum(100.f);
    });
});
```


或使用脚本

```js
ui.open({ root: { type: "slider", id: "mic", text: "Mic Volume: 100%", min: 0, max: 100, step: 1, value: 100 } });
```

## 图片

![居中标签的滑条](/components/slider.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `text(t)` | 居中标签，按原样绘制。滑条不会自动填入数值；要显示数值就在 `onValueChange` 里自己更新标签。 |
| `minimum(f)` / `maximum(f)` | 范围两端，默认 0 和 100。把一个设到另一端之外时，另一端会跟着移动。 |
| `step(f)` | 步长；0 表示连续。默认 1。 |
| `value(f)` / `value()` | 当前值，会被夹到范围内并按 `step` 取整。代码设置是程序行为，不触发 `onValueChange`。 |
| `fraction()` | 手柄在轨道上走过的比例，0 到 1。 |
| `valueText()` | 供你自己拼标签用的值文本：`"42"`、`"0.5"`。最多三位小数，末尾的零会去掉。 |
| `onValueChange(fn)` | 点击、拖动或按键改变值时触发。 |
| `readOnly(true)` | 可以聚焦，但玩家不能改值。 |
| `disabled(true)` / `required(true)` / `invalid(true)` | 常规控件状态；field 也能施加。 |

## 其他

### 布局与外观

轨道高 20 单位，宽度跟随所在列拉伸；放在行里时按标签宽度加 16 单位内边距，至少 60。手柄是宽 5 单位的竖条，上下各内缩 1 单位；它的左边缘走过「轨道宽减去手柄宽」的距离，所以 `minimum` 在左端、`maximum` 在右端。标签画在轨道中央，手柄盖在标签之上。

轨道是带圆角的凸起表面（`Theme::button`，指针悬停或键盘聚焦时为 `Theme::buttonHover`），边缘用 `Theme::panelBorder`；手柄和标签用 `Theme::text`。样式或样式表的 `background-color`、`border-color`、`color` 会替换这些，和其他控件一致。

### 交互

在轨道任意位置按下就会取指针下的值并捕获指针，拖动会一直更新到松开；拖出轨道会夹到两端。聚焦后，左/下和右/上按一个 `step` 移动，按住 Shift 移动十个 `step`，Home/End 跳到两端。连续滑条（`step(0)`）用范围的 5% 作为方向键步长。`readOnly` 仍可聚焦、按键也会被消费，但值不变。

非法状态给轨道叠加红色并改用红色边缘，和开关一致。

## FAQ

**用代码设置 `value` 会触发 `onValueChange` 吗？** 不会。点击、拖动或按键改值时才触发；代码设置是静默的。

**怎么显示 "Mic Volume: 100%"？** 标签就是普通文本，值变化时自己拼：

```cpp
slider->onValueChange([raw = slider.get()](float value) {
    raw->text("Mic Volume: " + raw->valueText() + "%");
});
```

**为什么连续滑条用方向键是一格 5% 在跳？** `step(0)` 时方向键移动范围的 5%；想要固定的按键步长就给滑条设一个 `step`。
