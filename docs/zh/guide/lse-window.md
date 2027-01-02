# 窗口参考

窗口用一个普通对象描述，这一页是将讲述对象的参考，整条链和快速开始见[脚本支持（LSE）](/zh/guide/lse)。

## 形状

```js
ui.open({
  theme: { panel: "#101014" },        // 可选：主题 token 的任意子集
  root: {                             // 树；省略它时，文档本身当根（见下）
    type: "column",
    gap: 8,
    children: [
      { type: "label", text: "设置" },
      { type: "input", id: "nick", value: "Steve" },
      { type: "button", id: "ok", text: "确定" }
    ]
  }
});
```

顶层是 `{ theme?: 主题, root: 节点 }`。只有 `children` 没有 `root` 的文档会被套进一个纵向 column，所以 `{ children: [...] }` 就是简单堆叠的短写法。

## 节点类型

| `type` | 构建什么、读哪些键 |
| --- | --- |
| `label`（`text`） | 文本块：`text`、`size`、`align`、`wrap`、`maxWidth`、`maxLines`、`elide`、`muted`、`color`、`lineSpacing`、`verticalAlign` |
| `button` | `text`、`variant`（`default` / `secondary` / `destructive` / `outline` / `link`）、`size`（`xsmall` / `small` / `default` / `large`）、`disabled` |
| `badge` | `text`、`variant`（`default` / `secondary` / `outline` / `destructive`） |
| `input`（`textfield`） | `value`、`placeholder`、`kind`（`text` / `password` / `search` / `file`）、`maxLength`、`disabled`、`invalid`、`required`、`filePath`、`chooseText`、`emptyFileText` |
| `checkbox` | `text`、`checked`、`indeterminate`、`readOnly`、`disabled`、`invalid`、`required` |
| `switch`（`toggle`） | `text`、`checked`、`readOnly`、`disabled`、`invalid`、`required` |
| `select`（`dropdown`） | `placeholder`、`value`、`items: [{ value, label?, disabled? }]`、`disabled`、`required`、`open` |
| `slider`（`range`） | `text`（按原样显示的标签）、`min`、`max`、`step`、`value`、`disabled`、`readOnly`、`invalid`、`required` |
| `radio`（`radiogroup`） | `value`、`options: [{ value, text?, disabled? }]`、`direction`（`horizontal` / `vertical`）、`gap`、`disabled`、`readOnly`、`invalid`、`required` |
| `image` | `source`（纹理路径或本地文件）、`fit`（`contain` / `cover` / `stretch`）、`tint` |
| `link` | `text`、`size` |
| `breadcrumb` | `separator`、`items: [字符串 \| { text, value?, clickable? }]`（最后一项是当前页） |
| `colorpicker`（`color-picker`） | `value`、`disabled`、`size`（`medium` / `small` / `mini`）、`showAlpha`、`colorFormat`（`hex` / `rgb` / `hsl` / `hsv`）、`predefine`、`clearText`、`confirmText` |
| `navmenu`（`nav-menu`） | `mode`（`vertical` / `horizontal`）、`collapse`、`background`、`textColor`、`activeTextColor`、`active`、`opened`、`uniqueOpened`、`trigger`（`hover` / `click`）、`hideDelay`、`router`、`collapseTransition`、`items: [{ index, title, icon, route, disabled, children }]` |
| `tooltip` | `content`、`placement`、`effect`（`dark` / `light`）、`offset`、`showArrow`、`openDelay`、`hideAfter`、`enterable`、`manual`、`disabled`、`visible`，以及被包裹的 `trigger` 节点 |
| `row` / `column`（`hstack` / `vstack` / `stack`） | 同轴排列的子节点：`gap`、`children`；子节点的 `stretch` 分走剩余空间 |
| `grid` | 等宽单元格：`columns`、`gap`、`children` |
| `scroll`（`scrollview`） | `viewport`、`wheelStep`、`scrollbar`，以及 `content`（单个节点）或 `children` |
| `field` | 标签、说明和控件：`label`、`description`、`orientation`、`gap`、`disabled`、`invalid`、`required`、`control` |
| `table` | `columns` / `rows`（数字，或 `{ value }` / `{ weight }`）、`cells: [{ row, column, control }]`、`columnGap`、`rowGap`、`padding`、`cellPadding`、`border`、`borderColor` |

未知的 `type`，或者根本不是对象的节点，会让整份文档失败，`ui.lastError()` 会给出原因。

## 基础属性

每个节点在自身键之外都可以带：

| 键 | 含义 |
| --- | --- |
| `id` | 命令和事件使用的名字。没给的交互控件会自动得到 `auto-N`，`ui.ids()` 会列出来 |
| `className` | 选择样式表规则（`Panel.wide` 匹配 `className: "panel wide"`） |
| `stretch` | 在 row / column 里，这个子节点分走剩余空间的比例 |
| `margin` | 节点四周保留的空间 |
| `width`、`height` | 固定尺寸；不给则自行测量 |
| `minWidth`、`minHeight`、`maxWidth`、`maxHeight` | 对测量结果的上下限 |
| `clickable` | 让非按钮节点也上报 `click` 事件 |
| `style` | 样式对象，见下 |

## style 对象

`style` 用的是样式表里的同一套名字，效果等同于只针对这个节点的规则：

| 组 | 键 |
| --- | --- |
| 绘制 | `color`、`backgroundColor`、`borderColor`、`borderWidth`、`borderRadius`、`opacity` |
| 空间 | `padding`、`margin`、`gap`、`width`、`height`、`minWidth`、`minHeight`、`maxWidth`、`maxHeight` |
| 文本 | `fontSize`、`lineHeight`、`letterSpacing`、`textAlign`、`verticalAlign`、`fontWeight`、`fontStyle`、`textTransform`、`whiteSpace`、`obfuscated` |
| 布局 | `visibility`、`display` |

同样的名字和含义在[样式](/zh/components/style)里有完整说明；节点的 `style` 就是它的逐节点写法。

## 长度与颜色

长度是数字（GUI 单位）或带单位的字符串：`"12px"`、`"1.5em"`、`"2ex"`、`"50%"`、`"1cm"`、`"10mm"`、`"1in"`、`"12pt"`、`"1pc"`。`em` 按文档的基础字号解析，也就是主题的 `fontSize`。

颜色是 `"#RRGGBB"`、`"#AARRGGBB"`，或 `[r, g, b]` / `[r, g, b, a]`（分量 0..255）。

## 主题 token

`theme`（`open` 里，或之后用 `ui.setTheme`）可以只给其中任意子集：

| 组 | token |
| --- | --- |
| 颜色 | `text`、`textMuted`、`panel`、`panelBorder`、`accent`、`primary`、`primaryHover`、`primaryText`、`button`、`buttonHover`、`secondary`、`secondaryHover`、`destructive`、`destructiveHover`、`destructiveText`、`input`、`inputHover`、`inputBorder`、`invalid` |
| 尺寸 | `fontScale`、`fontSize`、`gap`、`scrim`、`windowPadding`、`padding` |
| 样式层 | `color`、`background`、`border`、`borderWidth`、`borderRadius`、`opacity`、`letterSpacing`、`bold`、`italic`、`obfuscated`、`textAlign`、`lineHeight`、`textTransform`、`whiteSpace`、`verticalAlign` |

没写到的 token 保持当前值。每个 token 画在哪里见[主题](/zh/components/theming)。

## 代码示例

```js
const ui = require("mods/BUL-LegacyRemoteCallApi/lib/BedrockUILib.js");

ui.open({
  theme: { panel: "#101014", primary: "#3B82F6", fontSize: 10 },
  root: {
    type: "column",
    gap: 8,
    children: [
      { type: "label", text: "加入服务器", size: 1.3 },
      {
        type: "field",
        label: "昵称",
        description: "其他玩家能看到。",
        required: true,
        control: { type: "input", id: "nick", placeholder: "Steve" }
      },
      { type: "checkbox", id: "remember", text: "记住我" },
      {
        type: "row",
        gap: 8,
        children: [
          { type: "button", text: "取消", variant: "secondary", id: "cancel" },
          { type: "button", text: "加入", id: "join", stretch: 1 }
        ]
      }
    ]
  }
});
```
