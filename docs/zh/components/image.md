# Image

游戏资源里的一张图片，或者本地图片文件

## 代码演示

```cpp
auto image = std::make_unique<bul::Image>("textures/ui/heart");
image->fixedSize(32.f, 32.f);
image->fit(bul::Image::Fit::Stretch);
image->tint(bul::Rgba::fromRgb(0x59A9FF));
```

本地文件用法相同，扩展名把它标记成文件路径：

```cpp
auto picture = std::make_unique<bul::Image>("C:/pics/banner.png");
picture->fixedSize(120.f, 40.f);
```

或者使用 Spec 树（同一张图片）：

```cpp
auto tree = bul::spec::build([](bul::spec::Builder& ui) {
    ui.image("textures/ui/heart", [](bul::Image& image) {
        image.fixedSize(32.f, 32.f);
        image.fit(bul::Image::Fit::Stretch);
    });
});
```

或用脚本：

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

## 图片

![游戏资源里的一张图片，或者本地图片文件](/components/image.webp)

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `Image(source, fit)` | 图片来源和填充方式。`source` 是游戏资源路径（如 `textures/ui/heart`）或本地图片文件路径（`.png`、`.jpg`、`.jpeg`、`.bmp`、`.tga`）。 |
| `source(t)` / `source()` | 设置或更换来源：资源路径或本地文件路径。 |
| `fit(Fit)` / `fit()` | `Contain`（保持宽高比居中放入，默认）、`Cover`（填满并裁掉溢出）、`Stretch`（两个方向都拉满）。 |
| `tint(rgba)` / `tint()` | 与图片颜色相乘；白色（默认）表示原样显示。 |

## 其他

### 尺寸

测量尺寸就是来源的自然尺寸：纹理或图片文件的像素宽高，按 GUI 单位绘制。样式里的
`width` / `height`、`fixedSize` 或尺寸界限会覆盖它，可用宽度会把它夹住。画布不认识
这个来源时报告 0，控件退回 16 单位的方块，保证仍然看得见。

纵向 `Stack` 会把子控件横向拉伸，所以在默认的 `Contain` 下图片保持原宽高比居中；
`Stretch` 恰好填满盒子，`Cover` 会溢出并被裁剪控件自己的边界。

### 外观

`tint` 与图片颜色相乘。`opacity`、`visibility`、`display` 与所有控件一致。图片本身
不画背景和边框；需要底框就放进一个有样式的 `Stack`。

### 加载

`source` 是不带扩展名的资源路径，由游戏的 UI 纹理加载器解析，所以资源包添加的纹理
也能用。加载器不认识的路径会返回游戏的缺省纹理占位图，画布会跳过它而不是画出来。

扩展名为 `.png`、`.jpg`、`.jpeg`、`.bmp` 或 `.tga` 的 source 按本地文件处理：用
stb_image 解码（PNG、JPG、BMP、TGA，RGBA），首次绘制时上传成运行时纹理并在本次会话
内缓存，所以每个文件只读一次、传一次。相对路径相对于游戏工作目录解析，绝对路径按
原样使用。读不出来或解不了的文件什么都不画，和未知资源一样。

## FAQ

**为什么什么都没画？** 资源路径是 UI 加载器不认识的纹理（缺省纹理占位图不会被绘制），
或者本地文件读不出来、解不了；两种情况控件都什么都不画。

**怎么显示本地 PNG 文件？** 把路径作为 `source`
（`Image("C:/pics/banner.png")` 或 `Image("pics/banner.png")`），扩展名就是文件标记。

**为什么图片保持原形状、没有铺满一行？** 默认的 `Contain` 保持宽高比。要铺满用
`fit(Image::Fit::Stretch)`，或者给它 `fixedSize`。

**怎么给纹理染色？** `tint(Rgba::fromRgb(...))` 与图片颜色相乘；默认白色表示不变。
