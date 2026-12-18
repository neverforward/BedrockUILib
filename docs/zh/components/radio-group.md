# 单选组

选择单个内容

## 代码演示

```cpp
auto group = std::make_unique<bul::RadioGroup>();
group->add("starter", "Starter");
group->add("pro", "Pro");
group->add("team", "Team", /* disabled */ true);
group->onValueChange([](std::string const& value) { /* 新选择 */ });
field->control(std::move(group));
```

或者使用 Spec 树

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.radio(
        {
            {.value = "starter", .text = "Starter"},
            {.value = "pro", .text = "Pro"},
            {.value = "team", .text = "Team", .disabled = true},
        },
        "",
        [](bul::RadioGroup& group) {
            group.onValueChange([](std::string const& value) { /* 新选择 */ });
        }
    );
});
```


或使用脚本

```js
ui.open({
  root: {
    type: "field",
    label: "Plan",
    control: {
      type: "radio",
      id: "plan",
      options: [
        { value: "starter", text: "Starter" },
        { value: "pro", text: "Pro" },
        { value: "team", text: "Team", disabled: true }
      ]
    }
  }
});
```

## 图片

![选择单个内容](/components/radio_group.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `add(value, text, disabled)` | 一个选项。value 是 `value()` 返回、`onValueChange` 上报的值。 |
| `value(v)` / `value()` | 选中的值，未选时为空。程序行为，无回调。 |
| `onValueChange(fn)` | 用户选中不同选项时触发；重复点同一个不触发。 |
| `direction(...)` / `gap(...)` | `Vertical`（默认）或 `Horizontal` 排列，间距规则同 Stack。 |
| `disabled(true)` | 所有选项变灰并退出焦点顺序。 |
| `readOnly(true)` | 选项仍可聚焦，但选择不能变。 |
| `invalid(true)` / `required(true)` | field 都能施加。未选中的 invalid 组让每个圆盘都带红色调；选中后只有选中的那个变红。 |

## 其他

### 行为

圆盘是 11 单位的像素圆，按行 span 绘制，和复选框同一套只分颜色的规则（未选表面色、选中 accent、无边框）。点选项即选中；空格选中聚焦的选项；上下左右方向键移动选择（跳过禁用项）；Tab 在选项间走。

## FAQ

**用 `value(v)` 设置会触发 `onValueChange` 吗？** 不会：`value(v)` 是程序行为、不触发回调，重复选同一个也不触发。

**怎么只禁用某一个选项？** 给 `add` 的第三个参数传 `true`，示例里的 Team 就是这样；组上的 `disabled(true)` 会让所有选项变灰并退出焦点顺序。

**选项能横着排吗？** 可以，`direction(...)` 传 `Horizontal`；默认是 `Vertical`，间距由 `gap(...)` 按 Stack 的规则给出。
