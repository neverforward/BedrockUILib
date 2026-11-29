# 主题

为组件提供统一的样式

## 代码演示

```cpp
bul::Theme theme = bul::Theme::neutral();
theme.accent = bul::Rgba::fromRgb(0x59A9FF);
theme.input  = bul::Rgba::fromRgb(0x101319);
bul::setTheme(theme);
```

## FAQ

**怎么拿到一整套现成配色？** `bul::Theme::neutral()` 返回完整的一套，只需要改掉要变的字段，再交给 `bul::setTheme`。

**只想改一个颜色怎么办？** 直接给 `Theme` 值上的那个字段赋值（`theme.accent`、`theme.input`），再调用 `bul::setTheme(theme)`。
