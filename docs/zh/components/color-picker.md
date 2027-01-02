# 颜色选择器

一个色块按钮，点开后是面板：饱和度/明度方块、色相条、可选的透明度条、可编辑的十六进制文本、预定义色块以及「清空 / 确定」。

## 代码演示

```cpp
#include "bul/Widget.h" // ColorPicker 和其他控件

auto picker = std::make_unique<bul::ColorPicker>(bul::Rgba::fromRgb(0x409EFF));
picker->showAlpha(true);
picker->colorFormat(bul::ColorPicker::Format::Rgb);
picker->predefine({
    bul::Rgba::fromRgb(0x409EFF),
    bul::Rgba::fromRgb(0x67C23A),
    bul::Rgba::fromRgb(0xE6A23C),
});
picker->onChange([](bul::Rgba color) { /* 确认后的绑定值 */ });
picker->onActiveChange([](bul::Rgba color) { /* 拖动时面板上显示的颜色 */ });
```

或者用 spec builder：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.colorPicker(bul::Rgba::fromRgb(0x409EFF), [](bul::ColorPicker& picker) {
        picker.size(bul::ColorPicker::Size::Small);
        picker.showAlpha(true);
        picker.colorFormat(bul::ColorPicker::Format::Hex);
    });
});
```

或用脚本：

```js
ui.open({
  root: {
    type: "colorpicker",
    id: "accent",
    value: "#409EFF",
    size: "small",
    showAlpha: true,
    colorFormat: "hex",
    predefine: ["#409EFF", "#67C23A", "#E6A23C"]
  }
});
```

确认颜色后上报 `{ type: "change", id: "accent", value: "#59A9FFFF" }`；
`ui.setValue` 和 `ui.getValue` 使用同样的 `#RRGGBB` / `#AARRGGBB` 文本。

## 图片

![颜色选择器面板、色相条与数值框](/components/color_picker.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `value(Rgba)` / `value()` | 绑定的颜色；代码写入不会触发 `onChange`。 |
| `clear()` / `empty()` | 清空绑定值（透明黑），未禁用时触发 `onChange`。 |
| `disabled(bool)` / `disabled()` | 禁用后不能打开、聚焦或接受输入。 |
| `size(Size)` / `size()` | 触发按钮尺寸：`Medium`（26）、`Small`（22）或 `Mini`（18）。 |
| `showAlpha(bool)` / `showAlpha()` | 显示透明度条；开启后绑定值保留 alpha 通道。 |
| `colorFormat(Format)` / `colorFormat()` | `valueText()` 用什么格式表示颜色。 |
| `predefine(colors)` / `predefine()` | 面板顶部的预定义色块。 |
| `onChange(fn)` | 绑定值变化时触发（确定、清空）。 |
| `onActiveChange(fn)` | 拖动时面板上显示的颜色变化就触发。 |
| `open(bool)` / `open()` | 代码打开或关闭面板。 |
| `valueText()` | 按 `colorFormat` 表示绑定值（清空后为空串）。 |
| `clearText(text)` / `confirmText(text)` | 两个操作按钮的文字（默认 `Clear` / `OK`）。 |
| `apply(spec::ColorPicker const&)` | 应用 spec 节点。 |

### 颜色格式

| 取值 | 不含透明度 | 含透明度 |
| --- | --- | --- |
| `Hex` | `#RRGGBB` | `#RRGGBBAA` |
| `Rgb` | `rgb(r, g, b)` | `rgba(r, g, b, a)` |
| `Hsl` | `hsl(h, s%, l%)` | `hsla(h, s%, l%, a)` |
| `Hsv` | `hsv(h, s%, v%)` | `hsva(h, s%, v%, a)` |

### Spec 树

| 成员 | 含义 |
| --- | --- |
| `ui.colorPicker(value, configure)` | builder：创建选择器并执行 `configure`。 |
| `spec::ColorPicker` | 结构体节点：`value`、`disabled`、`size`、`showAlpha`、`colorFormat`、`predefine`、`clearText`、`confirmText`、`onChange`、`onActiveChange`。 |

## 其他

触发按钮是一个方形色块：点击打开面板；再次点击、点击面板外或按 Escape 都会关闭且不提交。面板里：

- 拖动饱和度/明度方块、色相条（以及开启后的透明度条）；每次变化触发 `onActiveChange`；
- 点击预定义色块，把它设为当前颜色；
- 数值框始终显示面板里的当前颜色，拖动时跟着实时变化；点击后编辑十六进制文本（`#RRGGBB` 或 `#RRGGBBAA`），输入会替换原来的值，回车生效；Backspace 删除字符；
- 清空：清空绑定值；确定（或回车）：提交当前颜色并触发 `onChange`。

面板是一个弹出层，和 `Select` 的下拉一样：画在整棵树之上，打开期间优先拿到指针。

## FAQ

**为什么拖动不触发 `onChange`？** 拖动只改变面板上的当前颜色（`onActiveChange`）；绑定值只有在确定（OK）时才改变，所以可以按 Escape 或点击面板外取消。

**怎么在别处显示颜色文本？** `valueText()` 按 `colorFormat` 格式化绑定值，例如 `rgb(64, 158, 255)` 或 `#409EFF`。

**怎么支持透明度？** 打开 `showAlpha(true)`：面板多出透明度条，绑定值保留 alpha（hex 多两位 `AA`，其他格式多一个 alpha 分量）。
