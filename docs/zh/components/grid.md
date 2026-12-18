# 网格

网格系统

## 代码演示

```cpp
auto grid = std::make_unique<bul::Grid>(3); // 三列
grid->gap(6.f);
grid->add(std::make_unique<bul::Button>("One"));
grid->add(std::make_unique<bul::Button>("Two"));
grid->add(std::make_unique<bul::Button>("Three"));
```

或者使用 Spec 树

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.grid(
        3,
        [&] {
            ui.button("One", [] {});
            ui.button("Two", [] {});
            ui.button("Three", [] {});
        },
        [](bul::Grid& grid) { grid.gap(6.f); }
    );
});
```


或使用脚本

```js
ui.open({
  root: {
    type: "grid",
    columns: 3,
    gap: 6,
    children: [
      { type: "button", text: "One" },
      { type: "button", text: "Two" },
      { type: "button", text: "Three" }
    ]
  }
});
```

## 图片

![网格系统](/components/gird.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `Grid(columns)` / `columns(n)` | 每行的格子数；最后一行可以不满。 |
| `add(child)` | 追加一个格子，行优先。 |
| `gap(value)` | 格子间距；`< 0`（默认）用 `Theme::gap`。 |
| `measureContent` | 最宽的子控件 × 列数、最高的 × 行数，加上间距。 |

## 其他

### 布局

实现上：布局时把区域均分成 `columns` 个等宽格，再把每个子控件拉伸到它的格子。

## FAQ

**怎么改格子间距？** `gap(value)`；传负值（也就是默认）时用 `Theme::gap`。

**最后一行可以不满吗？** 可以：`columns(n)` 是每行的格子数，最后一行可以不满。

**网格的测量尺寸怎么算？** 最宽的子控件 × 列数、最高的 × 行数，再加上间距。
