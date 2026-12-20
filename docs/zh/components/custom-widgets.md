# 自定义控件

继承 `Widget`，通过 `Canvas` 绘制，再注册类型，让 spec 树可以按名字创建它、样式表可以选中它。

## 代码演示

```cpp
#include "bul/SpecBuilder.h"
#include "bul/Widget.h"

class Gauge : public bul::Widget {
public:
    static constexpr std::string_view kTypeName{"Gauge"};

    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }

    Gauge& value(float next) noexcept {
        mValue = next;
        return *this;
    }

    [[nodiscard]] bul::Size measureContent(float, bul::Theme const&, bul::Canvas const&) const override {
        return {80.f, 8.f};
    }

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Rect const box = bounds();
        bul::Widget::paintBox(canvas, box, 2.f, theme.panel, 1.f, 1.f);
        bul::Rect const bar{box.x + 1.f, box.y + 1.f, (box.width - 2.f) * mValue, box.height - 2.f};
        canvas.fill(bar, theme.accent, 1.f);
    }

private:
    float mValue{0.5f};
};

// 在模组加载时注册一次：
bul::registerWidget<Gauge>("Gauge");

// 在 spec 树里按名字创建：
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.custom("Gauge", [](bul::Widget& widget) {
        static_cast<Gauge&>(widget).value(0.7f);
    });
});
```

结构体写法的树也可以：

```cpp
auto root = bul::spec::build(bul::spec::Stack{.children = {bul::spec::custom("Gauge")}});
```

样式表用 `typeName()` 返回的同一个名字选中它：

```cpp
sheet.type("Gauge").set({.accentColor = bul::Rgba::fromRgb(0x7CFC00)});
```

## API

### Widget 可重写的钩子

| 成员 | 含义 |
| --- | --- |
| `typeName()` | 样式表 `type(...)` 匹配的元素名；应与控件注册时用的名字一致。 |
| `measureContent(availableWidth, theme, canvas)` | 在 margin 和尺寸约束之前的内容期望尺寸；`measure()` 会帮你套用那些约束。 |
| `paintContent(canvas, theme)` | 在 `bounds()` 里绘制；传入的 theme 已带上该控件的样式、可见性、透明度和文本格式。 |
| `hitTest(point)` | 指针下的控件；容器或非矩形形状需要重写。 |
| `press(point)` / `drag(point)` / `release()` | 指针输入；`press` 返回 true 即捕获指针。 |
| `activate()` / `activateAt(point)` | 点击；默认执行 `onClick` 回调。 |
| `key(stroke)` / `acceptsTextInput()` / `textInput(text)` | 键盘输入；`focusable()` 返回 true 才会进入 Tab 顺序。 |
| `state(name)` | 除内建的 hover/focus 外，供 `:pseudo` 规则判断的状态。 |
| `setHovered` / `setFocused` / `setControlState` | 宿主和容器推下来的状态。 |
| `children()` | 容器的子控件，结构选择器和布局依赖它。 |
| `paintOverlayContent` / `collectOverlays` / `overlayHitTest` / `dismissOverlay` | 绘制在整棵树之上的弹出层。 |

绘制辅助：`Widget::paintBox`、`Widget::paintBorder`（圆角盒，填充按边框内缩），以及 `Canvas::fill`、`outline`、`text`、`image` 和 `pushClip` / `popClip`。

### 注册表

| 函数 | 含义 |
| --- | --- |
| `registerWidget(name, factory)` | 按名字注册工厂；名字为空、已占用或工厂为空时返回 false。 |
| `registerWidget<T>(name)` | 同上，适用于可默认构造的控件类。 |
| `unregisterWidget(name)` | 移除注册；没注册过时返回 false。 |
| `createWidget(name)` | 创建一个实例；名字未注册时返回 nullptr。 |
| `isWidgetRegistered(name)` / `registeredWidgets()` | 是否已注册，以及按注册顺序的名字列表。 |

### Spec 树

| 成员 | 含义 |
| --- | --- |
| `ui.custom(type, configure)` | builder：按注册名创建并执行 `configure`；名字未知时什么都不加。 |
| `spec::custom(type)` | 结构体树的节点，按注册名创建。 |
| `ui.add(widget)` / `spec::factory(fn)` | 任意控件，注册与否都行。 |

## 其他

### 用控件拼控件

`Composite` 是持有子树并转发测量、布局、绘制、命中测试、滚轮、焦点和弹出层的基类，所以新控件可以由现成控件拼成一行或一列：

```cpp
class Counter : public bul::Composite {
public:
    Counter() {
        auto row    = std::make_unique<bul::Stack>(bul::Stack::Direction::Horizontal);
        auto value  = std::make_unique<bul::Label>("0");
        auto* shown = value.get();
        row->add(std::move(value));
        row->add(std::make_unique<bul::Link>("+1", [shown] { shown->text("1"); }));
        content(std::move(row));
    }

    static constexpr std::string_view kTypeName{"Counter"};
    [[nodiscard]] std::string_view typeName() const noexcept override { return kTypeName; }
};
```

子控件自己负责绘制、悬停和点击；组合控件只决定自己由什么组成。`Breadcrumb` 就是这样做的：一行水平的 `Stack`，里面是链接按钮（`Button::Type::Link`）和变淡的 `Label`。注册组合控件和注册其他自定义控件一样。

### 继承内建控件

内建控件都是普通类，子类可以保留它们的行为，只重写要改的部分：

```cpp
class StripedButton : public bul::Button {
public:
    using Button::Button;

    void paintContent(bul::Canvas& canvas, bul::Theme const& theme) const override {
        bul::Button::paintContent(canvas, theme);
        canvas.fill({bounds().x, bounds().y, 3.f, bounds().height}, theme.accent, 1.f);
    }
};
```

通过基类的取值接口（`text()`、`disabled()`、`value()` 等）读状态，需要保留原本尺寸或绘制时调用基类钩子；想让样式规则区分它与基类时，重写 `typeName()`。你自己写的控件同样是普通类：只要不标 `final`，别的类也能照样继承，也能用自己的名字注册：

```cpp
bul::registerWidget<StripedButton>("StripedButton");
```

注册表是全局的，存活到进程结束（或直到 `unregisterWidget`），所以在模组加载或启用时注册、禁用时注销。控件在调用线程上构造；注册表本身有锁保护，`createWidget` 在锁外调用工厂，所以工厂里可以再次访问注册表。

## FAQ

**一定要注册才能用自定义控件吗？** 不用。`Stack::add`、`ui.add(...)` 和 `spec::factory(...)` 接受任意 `Widget`。注册只是额外提供 `createWidget` 和 `custom(...)` 这种按名字创建的方式。

**为什么 `ui.custom("Gauge")` 什么都没加？** 名字还没注册，或者大小写不一致。未知名字会被静默跳过。

**样式表能选中我的控件吗？** 能。让 `typeName()` 返回与注册名相同的字符串，`sheet.type("Gauge")` 这类规则就会选中它；`:hover`、`:focus`、`state(name)` 和属性选择器与内建控件一样工作。传给 `paintContent` 的 theme 已经应用了匹配到的样式。

**怎么让它可交互？** 重写 `press`、`drag`、`release`，或者直接挂 `onClick(fn)`；指针、悬停和焦点由宿主路由。键盘输入则让 `focusable()` 返回 true 并重写 `key`。
