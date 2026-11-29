# Theming

One palette for every component

## Code demo

```cpp
bul::Theme theme = bul::Theme::neutral();
theme.accent = bul::Rgba::fromRgb(0x59A9FF);
theme.input  = bul::Rgba::fromRgb(0x101319);
bul::setTheme(theme);
```

## FAQ

**How do I get a complete palette to start from?** `bul::Theme::neutral()` returns
one, so only the fields that should differ need assigning before `bul::setTheme`.

**How do I change one colour?** Assign that field on the `Theme` value
(`theme.accent`, `theme.input`) and pass the result to `bul::setTheme(theme)`.
