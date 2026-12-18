# 滚动

包含滚动条的容器

## 代码演示

```cpp
auto list = std::make_unique<bul::Stack>(bul::Stack::Direction::Vertical);
for (int i = 1; i <= 20; ++i) {
    list->add(std::make_unique<bul::Label>("Row " + std::to_string(i)));
}

auto view = std::make_unique<bul::ScrollView>();
view->viewport(120.f); // 可见高度
view->content(std::move(list));
view->scrollBy(24.f);  // 代码控制滚动
```

或者使用 Spec 树

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.scroll(
        120.f,
        [&] {
            for (int i = 1; i <= 20; ++i) {
                ui.label("Row " + std::to_string(i));
            }
        },
        [](bul::ScrollView& view) { view.scrollBy(24.f); }
    );
});
```


或使用脚本

```js
const rows = [];
for (let i = 1; i <= 20; ++i) rows.push({ type: "label", text: "Row " + i });

ui.open({ root: { type: "scroll", viewport: 120, children: rows } });
```

## 图片

![包含滚动条的容器](/components/scroll.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `content(child)` | 唯一的内容控件，通常是 `Stack`。 |
| `viewport(n)` | 可见窗口的高度；`0`（默认）表示"和内容一样高"，也就是不滚动。 |
| `scrollbar(bool)` | 在右边缘画滚动条，默认开启。 |
| `scrollTo(value)` / `scrollBy(delta)` / `offset()` | 代码控制滚动；偏移会被夹到 `content - viewport` 范围内。 |
| `contentHeight()` / `scrollable()` | 测量出的内容高度，以及是否有内容被挡住。 |
| `wheelStep(n)` | 滚轮一格的滚动距离，默认 24 单位。 |

## 其他

### 布局

显示滚动条时内容会让出这条通道：通道宽 4 单位，内容再留 4 单位间隔，所以文字和控件不会压在滚动条上；不需要滚动时没有通道，内容用满宽度。

### 滚动条

滚动条由 `layout::scrollThumb` 求解：长度按可见比例缩短，位置随偏移滑动。内容画在 `Canvas::pushClip` 里，所以边缘的行会被视口裁掉而不是溢出；游戏里的画布把它映射到引擎的裁剪矩形。

滚动条可交互：按住滑块拖动就是滚动，点在轨道上会跳到那个位置并继续拖动；按下会捕获指针，所以滚动条下面的内容不会收到这次拖动。

### 滚轮

滚轮已经接到宿主输入：先交给指针下的控件，沿容器向上冒泡，`ScrollView` 每格滚动一个 `wheelStep`（默认 24 单位）。

## FAQ

**为什么滚动视图不滚动？** `viewport(n)` 默认是 `0`，也就是和内容一样高，没有内容被挡住；给它一个真实高度才会滚动。

**滚轮一格滚多远？** 一个 `wheelStep`，默认 24 单位；用 `wheelStep(n)` 改。

**代码里怎么滚动？** 用 `scrollTo(value)`、`scrollBy(delta)` 和 `offset()`；偏移会被夹到 `content - viewport` 范围内。
