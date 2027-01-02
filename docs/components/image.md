# Image

A picture from the game's resources or a local image file

## Code demo

```cpp
auto image = std::make_unique<bul::Image>("textures/ui/heart");
image->fixedSize(32.f, 32.f);
image->fit(bul::Image::Fit::Stretch);
image->tint(bul::Rgba::fromRgb(0x59A9FF));
```

A local file works the same way; the extension marks it as a file path:

```cpp
auto picture = std::make_unique<bul::Image>("C:/pics/banner.png");
picture->fixedSize(120.f, 40.f);
```

Or with a spec tree (the same image):

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.image("textures/ui/heart", [](bul::Image& image) {
        image.fixedSize(32.f, 32.f);
        image.fit(bul::Image::Fit::Stretch);
    });
});
```

Or use a script:

```js
ui.open({
  root: {
    type: "image",
    id: "heart",
    source: "textures/ui/heart",
    fit: "stretch",
    tint: "#59A9FF",
    width: 32,
    height: 32
  }
});
```

## Preview

![A picture from the game's resources or a local image file](/components/image.webp)

## API

### Members

| Member | Meaning |
| --- | --- |
| `Image(source, fit)` | The picture source and the fit mode. `source` is a game resource path (such as `textures/ui/heart`) or a local image file path (`.png`, `.jpg`, `.jpeg`, `.bmp`, `.tga`). |
| `source(t)` / `source()` | Sets or changes the source: a resource path or a local file path. |
| `fit(Fit)` / `fit()` | `Contain` (keep the aspect ratio inside the box, centred, the default), `Cover` (fill the box and crop the overflow), `Stretch` (fill both axes). |
| `tint(rgba)` / `tint()` | Multiplies the picture's colours; white (the default) leaves it unchanged. |

## Other

### Sizing

It is
the source's natural size: the texture's or file's pixel width and height, drawn
as GUI units. A style `width` / `height`, `fixedSize` or the size bounds override
it, and the offered width clamps it. A canvas that does not know the source
reports zero, and the widget falls back to a 16 unit square so it stays visible.

A vertical `Stack` stretches its children across the width, so with the default
`Contain` the picture stays centred at its own aspect ratio; `Stretch` fills the
box exactly and `Cover` overhangs it and is clipped to the widget's bounds.

### Appearance

`tint` multiplies the picture's colours. `opacity`, `visibility` and `display`
work as on every widget. The image paints no background or border of its own; put
it in a styled `Stack` if it needs a frame.

### Loading

`source` is a resource path without a file extension, resolved by the game's UI
texture loader, so textures added by resource packs work too. A path the loader
does not know comes back as the game's missing-texture placeholder, which the
canvas skips instead of drawing.

A source whose extension is `.png`, `.jpg`, `.jpeg`, `.bmp` or `.tga` is read as
a local file. It is decoded with stb_image (PNG, JPG, BMP and TGA, RGBA), uploaded
as a runtime texture on its first paint and cached for the session, so a file is
read and uploaded once. Relative paths resolve against the game's working
directory; an absolute path is used as written. A file that cannot be read draws
nothing, like an unknown resource.

## FAQ

**Why is nothing drawn?** For a resource path the UI loader did not know the
texture, and the missing-texture placeholder is never drawn; for a local file the
file could not be read or decoded. Either way the widget paints nothing.

**How do I show a local PNG?** Give its path as `source`
(`Image("C:/pics/banner.png")` or `Image("pics/banner.png")`); the extension marks
it as a file.

**Why does my picture keep its shape instead of filling the row?** `Contain` is
the default and keeps the aspect ratio. Use `fit(Image::Fit::Stretch)` to fill, or
give it a `fixedSize`.

**How do I tint a texture?** `tint(Rgba::fromRgb(...))` multiplies its colours;
the default white renders the texture unchanged.
