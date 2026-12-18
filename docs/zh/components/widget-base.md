# 控件基类

所有组件都继承 `Widget`，下面的属性到处都有。


在 LSE 插件里（`ui` 来自[脚本支持（LSE）](/zh/guide/lse)），这些公共属性就是节点上的普通字段：

```js
ui.open({
  root: {
    type: "label",
    id: "title",
    className: "heading",
    style: { color: "#3B82F6", padding: 4 },
    width: 240
  }
});
```

## API

### 成员

| 成员 | 含义 |
| --- | --- |
| `margin(all)` / `margin(h, v)` | 父控件测量和布局时给控件外侧留的空隙。 |
| `size()` / `width()` / `height()` | 布局后的尺寸，GUI 单位。 |
| `fixedSize(w, h)` / `fixedWidth(w)` / `fixedHeight(h)` | 覆盖测量尺寸；即使父控件给的更多，控件边界也钳制在这个值内。 |
| `minSize(w, h)` / `maxSize(w, h)` | 约束测量出的内容尺寸（0 = 不约束）。 |
| `onClick(fn)` | 让任何控件可点击：`Label` 挂上点击回调也能交互，虽然它本身没有动作。 |
| `onFocus(fn)` / `onBlur(fn)` | 宿主给键盘焦点或拿走焦点时触发。 |
| `onHover(fn)` | 指针进入或离开控件时调用 `fn(bool entered)`。 |
| `notifyClick` / `notifyFocus` / `notifyHover` | 宿主侧入口：先跑控件自己的反应，再跑回调。 |

## 其他

组件覆盖 `measureContent(...)`；`measure(...)` 套尺寸约束和 margin，所以所有控件走同一条尺寸路径。

## FAQ

**怎么防止被父控件拉伸？** 用 `fixedSize(w, h)`，或者 `fixedWidth(w)` / `fixedHeight(h)`：测量尺寸被覆盖，即使父控件给的更多，边界也钳制在这个值内。

**怎么让 `Label` 可以点击？** 挂一个 `onClick(fn)`：`Label` 带上点击回调就能交互，虽然它本身没有动作。

**`onClick` 和 `notifyClick` 有什么区别？** `notifyClick` 是宿主侧入口，先跑控件自己的反应，再跑回调。
